//! Steam library scanning (formerly `SteamUtil` + `ShortcutParser`).
//!
//! `steamlocate` handles finding Steam installs, library folders, app manifests
//! and `shortcuts.vdf`. This module adds what it doesn't cover: the
//! `compatdata` / `shadercache` folders, their sizes and orphan detection.

use std::collections::{BTreeSet, HashMap};
use std::fs;
use std::path::{Path, PathBuf};
use std::thread;

use steamlocate::{Library, SteamDir};

use crate::apps::{AppInfo, AppKind, CacheKind};
use crate::names;

/// Scan every Steam install and library on the system.
pub fn scan() -> Vec<AppInfo> {
    let steam_dirs = steamlocate::locate_all().unwrap_or_default();
    let libraries = library_paths(&steam_dirs);

    let mut apps: HashMap<String, AppInfo> = HashMap::new();

    // Installed Steam games, from appmanifest_*.acf in each library.
    for lib_path in &libraries {
        let Ok(library) = Library::from_dir(lib_path) else {
            continue;
        };
        for app in library.apps().filter_map(Result::ok) {
            let id = app.app_id.to_string();
            let name = app.name.unwrap_or_default();
            apps.entry(id.clone())
                .and_modify(|existing| {
                    if existing.name.is_empty() {
                        existing.name = name.clone();
                    }
                })
                .or_insert_with(|| AppInfo::new(id, name, AppKind::Steam));
        }
    }

    // Non-Steam games from every user's shortcuts.vdf.
    for steam_dir in &steam_dirs {
        let Ok(shortcuts) = steam_dir.shortcuts() else {
            continue;
        };
        for sc in shortcuts.filter_map(Result::ok) {
            let id = sc.app_id.to_string();
            apps.entry(id.clone())
                .or_insert_with(|| AppInfo::new(id, sc.app_name, AppKind::Shortcut));
        }
    }

    // compatdata / shadercache folders, keyed by app id folder name.
    let mut work: Vec<(String, CacheKind, PathBuf)> = Vec::new();
    let mut seen: BTreeSet<PathBuf> = BTreeSet::new();
    for lib_path in &libraries {
        for kind in [CacheKind::ShaderCache, CacheKind::CompatData] {
            let dir = lib_path.join("steamapps").join(kind.dir_name());
            let Ok(entries) = fs::read_dir(&dir) else {
                continue;
            };
            for entry in entries.filter_map(Result::ok) {
                if !entry.file_type().is_ok_and(|t| t.is_dir()) {
                    continue;
                }
                let Some(id) = entry.file_name().to_str().map(str::to_owned) else {
                    continue;
                };
                let path = normalize(&entry.path());
                if seen.insert(path.clone()) {
                    work.push((id, kind, path));
                }
            }
        }
    }

    // Folder sizes are the slow part, so measure them in parallel.
    let sizes = parallel_map(&work, |(_, _, path)| folder_size(path));

    let mut orphan_ids = Vec::new();
    for ((id, kind, path), size) in work.into_iter().zip(sizes) {
        let app = apps.entry(id.clone()).or_insert_with(|| {
            orphan_ids.push(id.clone());
            AppInfo::new(id, String::new(), AppKind::Orphan)
        });
        match kind {
            CacheKind::ShaderCache => {
                app.shader_cache_paths.push(path);
                app.shader_size += size;
            }
            CacheKind::CompatData => {
                app.compat_data_paths.push(path);
                app.compat_size += size;
            }
        }
    }

    // Orphans have no manifest, so ask the Steam store for their names.
    let resolved = parallel_map(&orphan_ids, |id| names::resolve(id));
    for (id, name) in orphan_ids.iter().zip(resolved) {
        if let Some(app) = apps.get_mut(id) {
            app.name = name;
        }
    }

    apps.into_values().collect()
}

/// All library root folders (the ones containing `steamapps/`), de-duplicated.
fn library_paths(steam_dirs: &[SteamDir]) -> Vec<PathBuf> {
    let mut libs = BTreeSet::new();

    for steam_dir in steam_dirs {
        // The install dir is always a library, even if libraryfolders.vdf is missing.
        let mut paths = vec![steam_dir.path().to_path_buf()];
        paths.extend(steam_dir.library_paths().unwrap_or_default());

        for path in paths {
            if path.join("steamapps").is_dir() {
                libs.insert(normalize(&path));
            }
        }
    }

    libs.into_iter().collect()
}

/// Resolve symlinks (e.g. `~/.steam/steam` -> `~/.local/share/Steam`) so the
/// same folder isn't counted twice.
fn normalize(path: &Path) -> PathBuf {
    fs::canonicalize(path).unwrap_or_else(|_| path.to_path_buf())
}

/// Total size of regular files under `path`. Symlinks are not followed.
pub fn folder_size(path: &Path) -> u64 {
    let mut total = 0;
    let mut stack = vec![path.to_path_buf()];

    while let Some(dir) = stack.pop() {
        let Ok(entries) = fs::read_dir(&dir) else {
            continue;
        };
        for entry in entries.filter_map(Result::ok) {
            let Ok(file_type) = entry.file_type() else {
                continue;
            };
            if file_type.is_dir() {
                stack.push(entry.path());
            } else if file_type.is_file() {
                total += entry.metadata().map(|m| m.len()).unwrap_or(0);
            }
        }
    }

    total
}

/// Map `f` over `items` using a few worker threads, preserving order.
fn parallel_map<T: Sync, R: Send + Default + Clone>(
    items: &[T],
    f: impl Fn(&T) -> R + Sync,
) -> Vec<R> {
    if items.is_empty() {
        return Vec::new();
    }

    let threads = thread::available_parallelism()
        .map(|n| n.get())
        .unwrap_or(4)
        .min(8)
        .min(items.len());
    let chunk = items.len().div_ceil(threads);
    let mut results = vec![R::default(); items.len()];

    thread::scope(|s| {
        for (inputs, outputs) in items.chunks(chunk).zip(results.chunks_mut(chunk)) {
            let f = &f;
            s.spawn(move || {
                for (input, output) in inputs.iter().zip(outputs) {
                    *output = f(input);
                }
            });
        }
    });

    results
}

/// Delete the given cache folders. Refuses anything that isn't directly inside
/// a `compatdata` / `shadercache` folder, as a guard against bad paths.
pub fn delete_folders(paths: &[PathBuf], kind: CacheKind) -> Vec<(PathBuf, std::io::Error)> {
    let mut errors = Vec::new();

    for path in paths {
        let parent_ok = path
            .parent()
            .and_then(Path::file_name)
            .is_some_and(|name| name == kind.dir_name());
        if !parent_ok {
            errors.push((
                path.clone(),
                std::io::Error::other(format!("not inside a {} folder", kind.dir_name())),
            ));
            continue;
        }

        if let Err(e) = fs::remove_dir_all(path)
            && e.kind() != std::io::ErrorKind::NotFound
        {
            errors.push((path.clone(), e));
        }
    }

    errors
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Prints what a real scan finds. Run with:
    /// `cargo test scan_summary -- --ignored --nocapture`
    #[test]
    #[ignore]
    fn scan_summary() {
        let start = std::time::Instant::now();
        let mut apps = scan();
        apps.sort_by(|a, b| a.app_id.cmp(&b.app_id));
        for a in &apps {
            println!(
                "{:>10} {:?} {:>10} {:>10}  {}",
                a.app_id, a.kind, a.compat_size, a.shader_size, a.name
            );
        }
        println!("{} apps in {:?}", apps.len(), start.elapsed());
    }

    fn temp_dir(name: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!("bsc-test-{name}-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn measures_folder_size() {
        let dir = temp_dir("size");
        fs::create_dir_all(dir.join("a/b")).unwrap();
        fs::write(dir.join("one"), [0u8; 100]).unwrap();
        fs::write(dir.join("a/b/two"), [0u8; 50]).unwrap();
        assert_eq!(folder_size(&dir), 150);
        fs::remove_dir_all(&dir).unwrap();
    }

    #[test]
    fn delete_refuses_paths_outside_cache_dirs() {
        let dir = temp_dir("delete");
        let good = dir.join("compatdata/123");
        let bad = dir.join("other/456");
        fs::create_dir_all(&good).unwrap();
        fs::create_dir_all(&bad).unwrap();

        let errors = delete_folders(&[good.clone(), bad.clone()], CacheKind::CompatData);

        assert!(!good.exists());
        assert!(bad.exists());
        assert_eq!(errors.len(), 1);
        fs::remove_dir_all(&dir).unwrap();
    }
}

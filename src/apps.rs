//! App data model plus filtering and sorting (formerly `AppInfo` + `SteamItemListModel`).

use std::cmp::Ordering;
use std::path::PathBuf;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AppKind {
    Steam,
    Shortcut,
    Orphan,
}

impl AppKind {
    /// Index used by the UI for badge text/colour.
    pub fn as_index(self) -> i32 {
        match self {
            AppKind::Steam => 0,
            AppKind::Shortcut => 1,
            AppKind::Orphan => 2,
        }
    }
}

#[derive(Debug, Clone)]
pub struct AppInfo {
    pub app_id: String,
    pub name: String,
    pub kind: AppKind,
    pub shader_cache_paths: Vec<PathBuf>,
    pub compat_data_paths: Vec<PathBuf>,
    pub shader_size: u64,
    pub compat_size: u64,
}

impl AppInfo {
    pub fn new(app_id: String, name: String, kind: AppKind) -> Self {
        Self {
            app_id,
            name,
            kind,
            shader_cache_paths: Vec::new(),
            compat_data_paths: Vec::new(),
            shader_size: 0,
            compat_size: 0,
        }
    }

    pub fn has_shader_cache(&self) -> bool {
        !self.shader_cache_paths.is_empty()
    }

    pub fn has_compat_data(&self) -> bool {
        !self.compat_data_paths.is_empty()
    }

    pub fn has_cache(&self) -> bool {
        self.has_shader_cache() || self.has_compat_data()
    }
}

/// Which cache folder an action applies to.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CacheKind {
    CompatData,
    ShaderCache,
}

impl CacheKind {
    pub fn paths(self, app: &AppInfo) -> &[PathBuf] {
        match self {
            CacheKind::CompatData => &app.compat_data_paths,
            CacheKind::ShaderCache => &app.shader_cache_paths,
        }
    }

    pub fn size(self, app: &AppInfo) -> u64 {
        match self {
            CacheKind::CompatData => app.compat_size,
            CacheKind::ShaderCache => app.shader_size,
        }
    }

    /// Name of the steamapps sub-directory this kind lives in.
    pub fn dir_name(self) -> &'static str {
        match self {
            CacheKind::CompatData => "compatdata",
            CacheKind::ShaderCache => "shadercache",
        }
    }
}

/// Order matches the filter ComboBox in the UI.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Filter {
    #[default]
    All,
    HasData,
    Steam,
    NonSteam,
    Orphan,
}

impl Filter {
    pub fn from_index(i: i32) -> Self {
        match i {
            1 => Filter::HasData,
            2 => Filter::Steam,
            3 => Filter::NonSteam,
            4 => Filter::Orphan,
            _ => Filter::All,
        }
    }

    fn matches(self, app: &AppInfo) -> bool {
        match self {
            Filter::All => true,
            Filter::HasData => app.has_cache(),
            Filter::Steam => app.kind == AppKind::Steam,
            Filter::NonSteam => app.kind == AppKind::Shortcut,
            Filter::Orphan => app.kind == AppKind::Orphan,
        }
    }
}

/// Order matches the sort ComboBox in the UI.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum SortBy {
    #[default]
    Name,
    AppId,
    CompatSize,
    ShaderSize,
}

impl SortBy {
    pub fn from_index(i: i32) -> Self {
        match i {
            1 => SortBy::AppId,
            2 => SortBy::CompatSize,
            3 => SortBy::ShaderSize,
            _ => SortBy::Name,
        }
    }

    fn compare(self, a: &AppInfo, b: &AppInfo) -> Ordering {
        match self {
            SortBy::Name => a
                .name
                .to_lowercase()
                .cmp(&b.name.to_lowercase())
                .then_with(|| a.name.cmp(&b.name)),
            // Numeric when both are numbers, so "730" sorts before "1091500".
            SortBy::AppId => match (a.app_id.parse::<u64>(), b.app_id.parse::<u64>()) {
                (Ok(x), Ok(y)) => x.cmp(&y),
                _ => a.app_id.cmp(&b.app_id),
            },
            SortBy::CompatSize => a.compat_size.cmp(&b.compat_size),
            SortBy::ShaderSize => a.shader_size.cmp(&b.shader_size),
        }
    }
}

/// Returns indices into `apps` that pass `filter`, ordered by `sort_by`.
pub fn filter_and_sort(
    apps: &[AppInfo],
    filter: Filter,
    sort_by: SortBy,
    descending: bool,
) -> Vec<usize> {
    let mut idx: Vec<usize> = (0..apps.len())
        .filter(|&i| filter.matches(&apps[i]))
        .collect();

    idx.sort_by(|&a, &b| {
        let ord = sort_by.compare(&apps[a], &apps[b]);
        if descending { ord.reverse() } else { ord }
    });

    idx
}

/// Human-readable size, e.g. "1.5 GB" (binary units, same as the QML formatter).
pub fn format_bytes(bytes: u64) -> String {
    const UNITS: [&str; 5] = ["B", "KB", "MB", "GB", "TB"];

    if bytes == 0 {
        return "0 B".into();
    }

    let mut value = bytes as f64;
    let mut unit = 0;
    while value >= 1024.0 && unit < UNITS.len() - 1 {
        value /= 1024.0;
        unit += 1;
    }

    format!("{value:.1} {}", UNITS[unit])
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn formats_bytes() {
        assert_eq!(format_bytes(0), "0 B");
        assert_eq!(format_bytes(512), "512.0 B");
        assert_eq!(format_bytes(1536), "1.5 KB");
        assert_eq!(format_bytes(5 * 1024 * 1024 * 1024), "5.0 GB");
    }

    #[test]
    fn filters_and_sorts() {
        let mut a = AppInfo::new("730".into(), "b game".into(), AppKind::Steam);
        a.compat_size = 10;
        a.compat_data_paths.push("/x".into());
        let b = AppInfo::new("1091500".into(), "A game".into(), AppKind::Orphan);
        let apps = vec![a, b];

        assert_eq!(filter_and_sort(&apps, Filter::All, SortBy::Name, false), [1, 0]);
        assert_eq!(filter_and_sort(&apps, Filter::All, SortBy::AppId, false), [0, 1]);
        assert_eq!(filter_and_sort(&apps, Filter::All, SortBy::AppId, true), [1, 0]);
        assert_eq!(filter_and_sort(&apps, Filter::HasData, SortBy::Name, false), [0]);
        assert_eq!(filter_and_sort(&apps, Filter::Orphan, SortBy::Name, false), [1]);
    }
}

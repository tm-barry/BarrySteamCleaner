//! BarrySteamCleaner: clean up Steam compatdata and shadercache folders.

mod apps;
mod names;
mod settings;
mod steam;

use std::cell::RefCell;
use std::collections::HashSet;
use std::path::PathBuf;
use std::rc::Rc;
use std::thread;

use slint::{ComponentHandle, Model, ModelRc, SharedString, VecModel};

use apps::{AppInfo, CacheKind, Filter, SortBy, filter_and_sort, format_bytes};

slint::include_modules!();

#[derive(Default)]
struct State {
    /// Everything found by the last scan.
    apps: Vec<AppInfo>,
    /// Indices into `apps` in display order (after filter + sort).
    visible: Vec<usize>,
    /// Selected app ids. Remembered across filter changes, but only the ones
    /// visible under the current filter are counted or deleted.
    selected: HashSet<String>,
    busy: bool,
}

impl State {
    /// Selected apps that pass the current filter. This is what the footer
    /// summarises and what delete acts on, so hidden selections are never deleted.
    fn selected_visible(&self) -> impl Iterator<Item = &AppInfo> {
        self.visible
            .iter()
            .map(|&i| &self.apps[i])
            .filter(|a| self.selected.contains(&a.app_id))
    }

    /// Cache folders of the selected, visible apps.
    fn selected_paths(&self, kind: CacheKind) -> Vec<PathBuf> {
        self.selected_visible()
            .flat_map(|a| kind.paths(a).iter().cloned())
            .collect()
    }
}

/// Owns the app state and keeps the UI in sync with it (formerly `AppManager`).
struct Controller {
    ui: slint::Weak<AppWindow>,
    state: RefCell<State>,
    model: Rc<VecModel<AppEntry>>,
}

impl Controller {
    fn new(ui: &AppWindow) -> Rc<Self> {
        let model = Rc::new(VecModel::default());
        ui.global::<AppState>().set_apps(ModelRc::from(model.clone()));

        Rc::new(Self {
            ui: ui.as_weak(),
            state: RefCell::default(),
            model,
        })
    }

    fn with_state<R>(&self, f: impl FnOnce(&AppState) -> R) -> Option<R> {
        self.ui.upgrade().map(|ui| f(&ui.global::<AppState>()))
    }

    fn entry(app: &AppInfo, selected: bool) -> AppEntry {
        AppEntry {
            app_id: app.app_id.as_str().into(),
            name: app.name.as_str().into(),
            kind: app.kind.as_index(),
            compat_size: format_bytes(app.compat_size).into(),
            shader_size: format_bytes(app.shader_size).into(),
            has_compat: app.has_compat_data(),
            has_shader: app.has_shader_cache(),
            selected,
        }
    }

    /// Re-run filter + sort and replace the list contents.
    fn rebuild_list(&self) {
        let Some((filter, sort_by, descending)) = self.with_state(|s| {
            (
                Filter::from_index(s.get_filter_index()),
                SortBy::from_index(s.get_sort_index()),
                s.get_sort_descending(),
            )
        }) else {
            return;
        };

        let mut state = self.state.borrow_mut();
        state.visible = filter_and_sort(&state.apps, filter, sort_by, descending);

        let entries: Vec<AppEntry> = state
            .visible
            .iter()
            .map(|&i| {
                let app = &state.apps[i];
                Self::entry(app, state.selected.contains(&app.app_id))
            })
            .collect();
        self.model.set_vec(entries);
        drop(state);

        self.update_selection_summary();
    }

    fn update_selection_summary(&self) {
        let state = self.state.borrow();

        let total = |kind: CacheKind| state.selected_visible().map(|a| kind.size(a)).sum::<u64>();
        let any = |kind: CacheKind| state.selected_visible().any(|a| !kind.paths(a).is_empty());

        let selected_count = state.selected_visible().count();
        let all_selected = !state.visible.is_empty() && selected_count == state.visible.len();

        self.with_state(|s| {
            s.set_selected_count(selected_count as i32);
            s.set_all_selected(all_selected);
            s.set_selected_compat_size(format_bytes(total(CacheKind::CompatData)).into());
            s.set_selected_shader_size(format_bytes(total(CacheKind::ShaderCache)).into());
            s.set_selected_has_compat(any(CacheKind::CompatData));
            s.set_selected_has_shader(any(CacheKind::ShaderCache));
        });
    }

    fn toggle_selected(&self, app_id: &str) {
        {
            let mut state = self.state.borrow_mut();
            if !state.selected.remove(app_id) {
                state.selected.insert(app_id.to_owned());
            }
        }

        // Update just this row so the list keeps its scroll position.
        if let Some(row) = self.model.iter().position(|e| e.app_id == app_id) {
            let mut entry = self.model.row_data(row).unwrap();
            entry.selected = !entry.selected;
            self.model.set_row_data(row, entry);
        }

        self.update_selection_summary();
    }

    fn set_visible_selected(&self, selected: bool) {
        {
            let mut state = self.state.borrow_mut();
            let ids: Vec<String> = state
                .visible
                .iter()
                .map(|&i| state.apps[i].app_id.clone())
                .collect();
            for id in ids {
                if selected {
                    state.selected.insert(id);
                } else {
                    state.selected.remove(&id);
                }
            }
        }

        for row in 0..self.model.row_count() {
            let mut entry = self.model.row_data(row).unwrap();
            if entry.selected != selected {
                entry.selected = selected;
                self.model.set_row_data(row, entry);
            }
        }

        self.update_selection_summary();
    }

    fn set_busy(&self, busy: bool, message: &str) {
        self.state.borrow_mut().busy = busy;
        self.with_state(|s| {
            s.set_busy(busy);
            s.set_busy_message(message.into());
        });
    }

    fn show_error(&self, message: String) {
        self.with_state(|s| s.set_error_message(message.into()));
    }

    /// Run `work` on a background thread with the busy overlay up, then call
    /// `done` with its result back on the UI thread.
    fn run_background<T: Send + 'static>(
        self: &Rc<Self>,
        message: &str,
        work: impl FnOnce() -> T + Send + 'static,
        done: impl FnOnce(&Rc<Self>, T) + 'static,
    ) {
        if self.state.borrow().busy {
            return;
        }
        self.set_busy(true, message);

        let (tx, rx) = futures_channel::oneshot::channel();
        thread::spawn(move || {
            let _ = tx.send(work());
        });

        let this = self.clone();
        let spawned = slint::spawn_local(async move {
            let result = rx.await;
            this.set_busy(false, "");
            match result {
                Ok(value) => done(&this, value),
                Err(_) => this.show_error("Background task failed unexpectedly.".into()),
            }
        });
        if let Err(e) = spawned {
            self.set_busy(false, "");
            self.show_error(format!("Could not start background task: {e}"));
        }
    }

    fn scan(self: &Rc<Self>) {
        self.run_background("Scanning Steam libraries...", steam::scan, |this, apps| {
            {
                let mut state = this.state.borrow_mut();
                // Drop selections for apps that no longer exist.
                let ids: HashSet<&str> = apps.iter().map(|a| a.app_id.as_str()).collect();
                state.selected.retain(|id| ids.contains(id.as_str()));
                state.apps = apps;
            }
            this.rebuild_list();
        });
    }

    fn delete_selected(self: &Rc<Self>, kind: CacheKind) {
        let paths = self.state.borrow().selected_paths(kind);
        if paths.is_empty() {
            return;
        }

        let message = format!("Deleting {}...", kind.dir_name());
        self.run_background(
            &message,
            move || steam::delete_folders(&paths, kind),
            |this, errors| {
                if !errors.is_empty() {
                    let details: Vec<String> = errors
                        .iter()
                        .take(3)
                        .map(|(path, e)| format!("{}: {e}", path.display()))
                        .collect();
                    this.show_error(format!(
                        "Failed to delete {} folder(s). {}",
                        errors.len(),
                        details.join("; ")
                    ));
                }
                this.state.borrow_mut().selected.clear();
                this.scan();
            },
        );
    }

    fn open_folders(&self, app_id: &str, kind: CacheKind) {
        let paths: Vec<PathBuf> = {
            let state = self.state.borrow();
            state
                .apps
                .iter()
                .find(|a| a.app_id == app_id)
                .map(|a| kind.paths(a).to_vec())
                .unwrap_or_default()
        };

        for path in paths.iter().filter(|p| p.is_dir()) {
            if let Err(e) = open::that_detached(path) {
                self.show_error(format!("Could not open {}: {e}", path.display()));
            }
        }
    }
}

fn main() -> Result<(), slint::PlatformError> {
    let ui = AppWindow::new()?;

    // Matches the .desktop file name so Wayland compositors show our icon.
    // Must be set after the platform exists but before the window is shown.
    slint::set_xdg_app_id("barrysteamcleaner")?;
    let ctrl = Controller::new(&ui);
    let state = ui.global::<AppState>();

    state.set_app_version(SharedString::from(env!("CARGO_PKG_VERSION")));

    // Theme: restore the saved choice, save whenever the menu changes it.
    state.set_theme(settings::Settings::load().theme.as_index());
    let c = ctrl.clone();
    state.on_theme_changed(move || {
        let Some(index) = c.with_state(|s| s.get_theme()) else {
            return;
        };
        let settings = settings::Settings {
            theme: settings::Theme::from_index(index),
        };
        if let Err(e) = settings.save() {
            c.show_error(format!("Could not save settings: {e}"));
        }
    });

    let c = ctrl.clone();
    state.on_rescan(move || c.scan());

    let c = ctrl.clone();
    state.on_toggle_selected(move |id| c.toggle_selected(&id));

    let c = ctrl.clone();
    state.on_select_all(move || c.set_visible_selected(true));

    let c = ctrl.clone();
    state.on_deselect_all(move || c.set_visible_selected(false));

    let c = ctrl.clone();
    state.on_filter_changed(move || c.rebuild_list());

    let c = ctrl.clone();
    state.on_sort_changed(move || c.rebuild_list());

    let c = ctrl.clone();
    state.on_open_compat(move |id| c.open_folders(&id, CacheKind::CompatData));

    let c = ctrl.clone();
    state.on_open_shader(move |id| c.open_folders(&id, CacheKind::ShaderCache));

    let c = ctrl.clone();
    state.on_delete_compat(move || c.delete_selected(CacheKind::CompatData));

    let c = ctrl.clone();
    state.on_delete_shader(move || c.delete_selected(CacheKind::ShaderCache));

    ctrl.scan();
    ui.run()
}

#[cfg(test)]
mod tests {
    use super::*;
    use apps::AppKind;

    fn app(id: &str, kind: AppKind) -> AppInfo {
        let mut a = AppInfo::new(id.into(), id.into(), kind);
        a.compat_data_paths.push(format!("/lib/steamapps/compatdata/{id}").into());
        a.compat_size = 10;
        a
    }

    #[test]
    fn hidden_selections_are_not_deleted() {
        let mut state = State {
            apps: vec![app("1", AppKind::Steam), app("2", AppKind::Orphan)],
            ..Default::default()
        };
        state.selected.extend(["1".to_string(), "2".to_string()]);

        // Filter to Steam games only: app 2 is still selected but hidden.
        state.visible = filter_and_sort(&state.apps, Filter::Steam, SortBy::Name, false);

        assert_eq!(state.selected_visible().count(), 1);
        assert_eq!(
            state.selected_paths(CacheKind::CompatData),
            [PathBuf::from("/lib/steamapps/compatdata/1")]
        );

        // Back to All: the remembered selection applies again.
        state.visible = filter_and_sort(&state.apps, Filter::All, SortBy::Name, false);
        assert_eq!(state.selected_paths(CacheKind::CompatData).len(), 2);
    }
}

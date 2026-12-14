//! Name lookup for orphaned app ids through the Steam store API.

use std::collections::HashMap;
use std::sync::{LazyLock, Mutex};
use std::time::Duration;

static CACHE: LazyLock<Mutex<HashMap<String, String>>> = LazyLock::new(Default::default);

static AGENT: LazyLock<ureq::Agent> = LazyLock::new(|| {
    // ureq is built without a bundled crypto provider; use ring. It's
    // deprecated only for lacking post-quantum key exchange, which doesn't
    // matter for fetching public store names.
    #[allow(deprecated)]
    let _ = rustls::crypto::ring::default_provider().install_default();

    ureq::Agent::config_builder()
        .timeout_global(Some(Duration::from_secs(5)))
        .build()
        .into()
});

/// Returns the store name for `app_id`, or `"Unknown (<id>)"`.
///
/// Successful lookups are cached for the session; failures are not, so a
/// rescan retries them (e.g. after the network comes back).
pub fn resolve(app_id: &str) -> String {
    if let Some(name) = CACHE.lock().unwrap().get(app_id) {
        return name.clone();
    }

    match lookup(app_id) {
        Some(name) => {
            CACHE.lock().unwrap().insert(app_id.to_owned(), name.clone());
            name
        }
        None => format!("Unknown ({app_id})"),
    }
}

fn lookup(app_id: &str) -> Option<String> {
    // Folder names that aren't numeric ids can't be looked up.
    app_id.parse::<u32>().ok()?;

    let url = format!("https://store.steampowered.com/api/appdetails?appids={app_id}");
    let body = AGENT.get(&url).call().ok()?.body_mut().read_to_string().ok()?;
    let json: serde_json::Value = serde_json::from_str(&body).ok()?;

    let entry = json.get(app_id)?;
    if entry.get("success")?.as_bool() != Some(true) {
        return None;
    }

    entry
        .get("data")?
        .get("name")?
        .as_str()
        .filter(|n| !n.is_empty())
        .map(str::to_owned)
}

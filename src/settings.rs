//! Small persistent settings file:
//! `~/.config/tm-barry/BarrySteamCleaner/BarrySteamCleaner.conf` (`key=value` lines).

use std::collections::BTreeMap;
use std::fs;
use std::path::PathBuf;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Theme {
    #[default]
    System,
    Light,
    Dark,
}

impl Theme {
    /// Index used by the UI menu (0 = System, 1 = Light, 2 = Dark).
    pub fn as_index(self) -> i32 {
        match self {
            Theme::System => 0,
            Theme::Light => 1,
            Theme::Dark => 2,
        }
    }

    pub fn from_index(i: i32) -> Self {
        match i {
            1 => Theme::Light,
            2 => Theme::Dark,
            _ => Theme::System,
        }
    }

    fn as_str(self) -> &'static str {
        match self {
            Theme::System => "system",
            Theme::Light => "light",
            Theme::Dark => "dark",
        }
    }

    fn parse(s: &str) -> Self {
        match s.trim() {
            "light" => Theme::Light,
            "dark" => Theme::Dark,
            _ => Theme::System,
        }
    }
}

#[derive(Debug, Default)]
pub struct Settings {
    pub theme: Theme,
}

impl Settings {
    fn path() -> Option<PathBuf> {
        let config = std::env::var_os("XDG_CONFIG_HOME")
            .map(PathBuf::from)
            .filter(|p| p.is_absolute())
            .or_else(|| std::env::home_dir().map(|h| h.join(".config")))?;
        Some(config.join("tm-barry/BarrySteamCleaner/BarrySteamCleaner.conf"))
    }

    /// Load settings; a missing or unreadable file gives the defaults.
    pub fn load() -> Self {
        let contents = Self::path()
            .and_then(|p| fs::read_to_string(p).ok())
            .unwrap_or_default();
        Self::parse(&contents)
    }

    fn parse(contents: &str) -> Self {
        let values: BTreeMap<&str, &str> = contents
            .lines()
            .filter_map(|line| line.split_once('='))
            .map(|(k, v)| (k.trim(), v.trim()))
            .collect();

        Self {
            theme: values.get("theme").map(|v| Theme::parse(v)).unwrap_or_default(),
        }
    }

    fn serialize(&self) -> String {
        format!("theme={}\n", self.theme.as_str())
    }

    pub fn save(&self) -> std::io::Result<()> {
        let path = Self::path().ok_or_else(|| std::io::Error::other("no config directory"))?;
        if let Some(dir) = path.parent() {
            fs::create_dir_all(dir)?;
        }
        fs::write(path, self.serialize())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn round_trips_theme() {
        for theme in [Theme::System, Theme::Light, Theme::Dark] {
            let s = Settings { theme };
            assert_eq!(Settings::parse(&s.serialize()).theme, theme);
            assert_eq!(Theme::from_index(theme.as_index()), theme);
        }
    }

    #[test]
    fn defaults_on_missing_or_bad_values() {
        assert_eq!(Settings::parse("").theme, Theme::System);
        assert_eq!(Settings::parse("theme=purple\n").theme, Theme::System);
    }
}

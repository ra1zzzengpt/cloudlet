use serde::{Deserialize, Serialize};

#[derive(Deserialize, Serialize, Debug, Clone)]
pub struct Config {
    pub telegram_token: String,
    pub token: Option<String>,
    pub ca_path: std::path::PathBuf,
    pub user: String,
    pub password: String,
    pub host: String,
    pub port: String,
    pub db_name: String,
}

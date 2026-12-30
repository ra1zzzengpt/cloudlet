use crate::domain::error::Error;
use crate::domain::error::ErrorType::{
    CAError, ClientBuildError, NotFound, ReadError, RequestError,
};
use reqwest::{Certificate, Client};
use std::fmt::format;
use std::time::Duration;

#[derive(Clone)]
pub struct HttpConnection {
    token: String,
    client: Client,
}

pub struct AuthResponse {
    pub session_token: String,
}

impl AuthResponse {
    pub fn new(session_token: String) -> Self {
        Self { session_token }
    }
}

impl HttpConnection {
    pub async fn from(ca_path: std::path::PathBuf, token: String) -> Result<Self, Error> {
        let pem = std::fs::read(ca_path)
            .map_err(|e| Error::new(ReadError, format!("Error reading CA file: {}", e)))?;
        let cert = Certificate::from_pem(&pem)
            .map_err(|e| Error::new(CAError, format!("Error reading CA certificate: {}", e)))?;
        let client = Client::builder()
            .add_root_certificate(cert)
            .timeout(Duration::from_secs(30))
            .build()
            .map_err(|e| Error::new(ClientBuildError, format!("Error building client: {}", e)))?;
        Ok(Self { token, client })
    }

    pub async fn try_auth(&self, pair_token: &String) -> Result<AuthResponse, Error> {
        let json = serde_json::json!({"pair_token": pair_token});
        let response = self
            .client
            .post("/auth/login")
            .timeout(Duration::from_secs(30))
            .bearer_auth(&self.token)
            .json(&json)
            .send()
            .await
            .map_err(|e| Error::new(RequestError, format!("Error sending pair token: {}", e)))?;
        let status = response.status();
        let json_body: serde_json::Value =
            serde_json::from_str(&response.text().await.map_err(|e| {
                Error::new(RequestError, format!("Error reading response body: {}", e))
            })?)
            .map_err(|e| {
                Error::new(RequestError, format!("Error deserializing response: {}", e))
            })?;
        if !status.is_success() {
            // ONLY FOR 404
            return Err(Error::new(
                NotFound,
                format!("Non-success status: {}, body: {}", status, &json_body),
            ));
        }
        Ok(AuthResponse::new(String::from(
            json_body["session_token"].as_str().ok_or_else(|| {
                Error::new(
                    RequestError,
                    format!("Unable package format: {}", json_body),
                )
            })?,
        )))
    }
    pub async fn try_logout(&self, session_token: String) -> Result<(), Error> {
        let json = serde_json::json!({"session_token": session_token});
        let response = self
            .client
            .post("/auth/logout")
            .timeout(Duration::from_secs(30))
            .json(&json)
            .bearer_auth(&self.token)
            .send()
            .await
            .map_err(|e| Error::new(RequestError, format!("Error sending pair token: {}", e)))?;
        let status = response.status();
        if !status.is_success() {
            return Err(Error::new(
                NotFound,
                format!("Non-success status: {}", status),
            ));
        }
        Ok(())
    }
}

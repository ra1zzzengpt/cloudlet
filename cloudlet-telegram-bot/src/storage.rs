use crate::domain::config::Config;
use crate::domain::error::ErrorType::{ParseError, WriteError};
use crate::domain::error::{Error, ErrorType};
use std::io::{Read, Write};

pub fn load_configuration(path: &std::path::PathBuf) -> Result<Config, Error> {
    let mut file = std::fs::File::open(&path)
        .map_err(|_| Error::new(ErrorType::CantOpenFile, "can't open file".to_owned()))?;

    let mut buffer = String::new();
    file.read_to_string(&mut buffer)
        .map_err(|_| Error::new(ErrorType::CantOpenFile, "can't read from file".to_owned()))?;

    let config: Config = serde_json::from_str(&buffer).map_err(|e| {
        Error::new(
            ParseError,
            format!("can't parse configuration: {}", e.to_string()),
        )
    })?;

    Ok(config)
}

pub fn save_configuration(path: &std::path::PathBuf, config: &Config) -> Result<(), Error> {
    let mut file = std::fs::File::create(&path)
        .map_err(|_| Error::new(ErrorType::CantOpenFile, "can't open file".to_owned()))?;

    file.write_all(
        serde_json::to_string_pretty(config)
            .map_err(|_| Error::new(ParseError, "can't parse configuration".to_owned()))?
            .as_bytes(),
    )
    .map_err(|_| Error::new(WriteError, "can't save configuration".to_owned()))
}

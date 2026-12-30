use crate::domain::error::ErrorType::{DatabaseColumnNotFound, DatabaseRowNotFound, RequestError};
use crate::domain::error::{Error, ErrorType};
use sqlx::{PgPool, Row};

impl From<sqlx::Error> for Error {
    fn from(e: sqlx::Error) -> Self {
        Error::new(ErrorType::DatabaseError, e.to_string())
    }
}

pub struct User {
    pub session_token: String,
}

#[derive(Clone)]
pub struct Database {
    pub pool: PgPool,
}

impl Database {
    pub async fn from(
        user: String,
        password: String,
        host: String,
        port: String,
        db_name: String,
    ) -> Result<Self, Error> {
        let pool = PgPool::connect(
            format!("postgres://{user}:{password}@{host}:{port}/{db_name}").as_str(),
        )
        .await?;
        Ok(Database { pool })
    }

    pub async fn add_user(
        &self,
        telegram_account_id: u64,
        session_token: String,
    ) -> Result<(), Error> {
        // language=SQL
        sqlx::query("INSERT INTO users (telegram_id, session_token) VALUES ($1, $2, $3)")
            .bind(telegram_account_id as i64)
            .bind(session_token)
            .execute(&self.pool)
            .await?;
        Ok(())
    }

    pub async fn delete_user(&self, telegram_account_id: u64) -> Result<String, Error> {
        let row =
            sqlx::query("DELETE FROM users WHERE telegram_id = $1 RETURNING session_token")
                .bind(telegram_account_id as i64)
                .fetch_optional(&self.pool)
                .await?;
        if let Some(row) = row {
            let session_token: String = row.try_get("session_token")?; //.map_err(|e| Error::new(DatabaseColumnNotFound, format!("Error getting session token: {}", e)))?;
            return Ok(session_token);
        }
        Err(Error::new(
            DatabaseRowNotFound,
            String::from("User does not exist"),
        ))
    }

    pub async fn get_session_token(&self, telegram_account_id: u64) -> Result<String, Error> {
        let row = sqlx::query("SELECT session_token FROM users WHERE telegram_id = $1")
            .bind(telegram_account_id as i64)
            .fetch_one(&self.pool)
            .await?;
        Ok(row.try_get("session_token")?)
    }
}

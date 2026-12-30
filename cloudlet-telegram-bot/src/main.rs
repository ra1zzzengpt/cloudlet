pub mod database;
pub mod domain;
pub mod http_connection;
pub mod storage;

use std::fmt::format;
use crate::database::Database;
use crate::domain::config::Config;
use crate::domain::error::Error;
use crate::domain::error::ErrorType::{NoParameters, NotFound, QueryError, RequestError};
use crate::http_connection::HttpConnection;
use crate::storage::{load_configuration, save_configuration};
use base64::{Engine, engine::general_purpose::URL_SAFE_NO_PAD};
use reqwest::Response;
use serde::Deserialize;
use std::path::PathBuf;
use std::vec;
use teloxide::prelude::*;
use teloxide::types::{InputFile, InlineKeyboardMarkup, InlineKeyboardButton, };
use teloxide::utils::command::BotCommands;

#[derive(Debug, BotCommands, Clone)]
#[command(
    rename_rule = "lowercase",
    description = "These commands are supported:"
)]
enum Command {
    Start,
    Help,
    Login,
    Logout,
    Token,
    Files,
}

fn get_params(message: &str) -> Result<Vec<String>, Error> {
    let params = message
        .split_whitespace()
        .skip(1)
        .map(|s| String::from(s))
        .collect::<Vec<String>>();
    if params.is_empty() {
        return Err(Error::new(NoParameters, "no parameters given".to_owned()));
    }
    Ok(params)
}

fn start_keyboard_session_token() -> InlineKeyboardMarkup {
    InlineKeyboardMarkup::new(vec![
        vec![
            InlineKeyboardButton::callback("Account info", "account_info"),
            InlineKeyboardButton::callback("Storage", "storage"),
        ],
        vec![
            InlineKeyboardButton::callback("Download file", "download_file"),
        ],
        vec![
            InlineKeyboardButton::callback("Upload file", "upload_file"),
        ],
        vec![
            InlineKeyboardButton::callback("Use token", "use_token"),
        ],
        vec![
            InlineKeyboardButton::callback("Help", "help"),
            InlineKeyboardButton::url("Site", "https://ra1zzzengpt.github.io/cloudlet/".parse().unwrap())
        ],
        vec![
            InlineKeyboardButton::callback("Logout", "logout"),
        ]
    ])
}

fn start_keyboard() -> InlineKeyboardMarkup {
    InlineKeyboardMarkup::new(vec![
        vec![
            InlineKeyboardButton::callback("Login", "login"),
        ],
        vec![
            InlineKeyboardButton::callback("Use token", "use_token"),
        ],
        vec![
            InlineKeyboardButton::callback("Help", "help"),
            InlineKeyboardButton::url("Site", "https://ra1zzzengpt.github.io/cloudlet/".parse().unwrap())
        ],
    ])
}

fn keyboard_to_main_menu() -> InlineKeyboardMarkup {
    InlineKeyboardMarkup::new(vec![
        vec![
            InlineKeyboardButton::callback("Back", "back")
        ]
    ])
}

#[tokio::main]
async fn main() {
    let arguments = std::env::args().skip(1).collect::<Vec<String>>();

    let mut config = match load_configuration(&PathBuf::from("config.json")) {
        Ok(c) => c,
        Err(e) => {
            println!("{}", e);
            return;
        }
    };

    let database = match Database::from(
        config.user.clone(),
        config.password.clone(),
        config.host.clone(),
        config.port.clone(),
        config.db_name.clone(),
    )
    .await
    {
        Ok(d) => d,
        Err(e) => {
            println!("{}", e);
            return;
        }
    };

    let http_connection = match config.token.clone() {
        Some(token) => match HttpConnection::from(config.ca_path.clone(), token).await {
            Ok(c) => c,
            Err(e) => {
                println!("{}", e);
                return;
            }
        },
        None => {
            println!(
                "No token attached for bot verification on cloudlet server. Use ./cloudlet-telegram-bot --token to generate new token. (also you should add it to the verified tokens in the server configuration file)"
            );
            return;
        }
    };

    if arguments.contains(&"--token".to_owned()) {
        config.token = Some(URL_SAFE_NO_PAD.encode(rand::random::<[u8; 32]>()));
        if let Err(err) = save_configuration(&PathBuf::from("config.json"), &config) {
            println!("{}", err);
            return;
        }
    }

    let bot = Bot::new(config.telegram_token.clone());

    let handler = dptree::entry()
        .branch(
            Update::filter_message()
                .branch(
                    dptree::entry()
                        .filter_command::<Command>()
                        .endpoint(on_command),
                )
                .branch(dptree::endpoint(on_message)),
        )
        .branch(
            Update::filter_callback_query()
                .endpoint(on_callback_query),
        );

    Dispatcher::builder(bot, handler)
        .dependencies(dptree::deps![config, database, http_connection])
        .enable_ctrlc_handler()
        .build()
        .dispatch()
        .await;
}

async fn on_command(
    bot: Bot,
    message: Message,
    cmd: Command,
    config: Config,
    database: Database,
    http_connection: HttpConnection,
) -> ResponseResult<()> {
    match cmd {
        Command::Start => match database.get_session_token(message.from.clone().unwrap().id.0).await {
            Ok(_) => {
                bot.send_photo(message.chat.id, InputFile::file("assets/cloudlet-logo.png"))
                    .caption(format!(
                        "Welcome back, {}.\n\nSelect the item you are interested in.",
                        message.from.clone().unwrap().first_name
                    ))
                    .reply_markup(start_keyboard_session_token())
                    .await?;
            }
            Err(e) => {
                bot.send_photo(message.chat.id, InputFile::file("assets/cloudlet-logo.png"))
                    .caption("Welcome to Cloudlet!\nSelf-hosted project for content and file sharing.\nSelect the item you are interested in.")
                    .reply_markup(start_keyboard()).await?;
            }
        },
        Command::Help => {
            bot.send_message(message.chat.id, help_text()).await?;
        }
        Command::Login => {
            // Unwrap is safety because it filtered to command
            match get_params(message.text().unwrap()) {
                Ok(params) => match http_connection.try_auth(&params[0]).await {
                    Ok(auth) => {
                        match database
                            .add_user(message.from.clone().unwrap().id.0, auth.session_token)
                            .await
                        {
                            Ok(_) => {
                                bot.send_message(
                                    message.chat.id,
                                    format!(
                                        "Successfully logged in! Your telegram ID: {}",
                                        message.from.unwrap().id
                                    ),
                                )
                                .await?;
                            }
                            Err(e) => {
                                bot.send_message(
                                    message.chat.id,
                                    "Can't save your session token. Please try again later."
                                        .to_owned(),
                                )
                                .await?;
                            }
                        }
                    }
                    Err(e) => {
                        match e.error_type {
                            RequestError => {
                                bot.send_message(
                                    message.chat.id,
                                    "Now we can't connect to the server, try again later.",
                                )
                                .await?;
                            }
                            NotFound => {
                                bot.send_message(message.chat.id, "Your authentication credentials are not correct, please check it.").await?;
                            }
                            _ => {
                                bot.send_message(message.chat.id, "Something went wrong.")
                                    .await?;
                            }
                        }
                    }
                },
                Err(_) => {
                    bot.send_message(message.chat.id, "You must attach your Telegram account linking token from Cloudlet (to do this, go to your profile settings and click \"Pair with Telegram\").").await?;
                }
            }
        }
        Command::Logout => match database.delete_user(message.from.unwrap().id.0).await {
            Ok(session_token) => match http_connection.try_logout(session_token).await {
                Ok(_) => {
                    bot.send_message(
                        message.chat.id,
                        "You have successfully signed out of your account".to_owned(),
                    )
                    .await?;
                }
                Err(e) => {
                    bot.send_message(message.chat.id, "Something went wrong on the server. We have successfully deleted your entry from the local database. Be sure to liquidate the session token in the application.").await?;
                }
            },
            Err(e) => {
                bot.send_message(
                    message.chat.id,
                    "Your session token was not found, you continue to use without an account.",
                )
                .await?;
            }
        },
        Command::Token => {
            bot.send_message(message.chat.id, "IN WIP")
                .await?;
        }
        Command::Files => {
            bot.send_message(message.chat.id, "IN WIP")
                .await?;
        }
    }
    respond(())
}

async fn on_message(
    bot: Bot,
    message: Message,
    config: Config,
    database: Database,
    http_connection: HttpConnection,
) -> ResponseResult<()> {
    respond(())
}

async fn on_callback_query(
    bot: Bot,
    query: CallbackQuery,
    config: Config,
    database: Database,
    http_connection: HttpConnection,
) -> ResponseResult<()> {
    if let Some(msg) = query.message.as_ref() {
        let chat_id = msg.chat().id;
        let id = msg.id();
        match query.data.clone().unwrap().as_str() {
            "help" => {
                bot.edit_message_caption(chat_id,id).caption("This is a telegram bot of the Cloudlet project. In this bot you can manage your account (upload and download files). You can also use a temporary token, which can be obtained by the account owner, to download a file without authorization.").reply_markup(keyboard_to_main_menu()).await?;
            },
            "back" => {
                match database.get_session_token(query.from.clone().id.0).await {
                    Ok(_) => {
                        bot.edit_message_caption(chat_id, id)
                            .caption(format!(
                                "Welcome back, {}.\n\nSelect the item you are interested in.",
                                query.from.clone().first_name
                            ))
                            .reply_markup(start_keyboard_session_token())
                            .await?;
                    }
                    Err(e) => {
                        bot.edit_message_caption(chat_id, id)
                            .caption("Welcome to Cloudlet!\nSelf-hosted project for content and file sharing.\nSelect the item you are interested in.")
                            .reply_markup(start_keyboard()).await?;
                    }
                }
            },
            "logout" => {
                match database.delete_user(query.from.id.0).await {
                    Ok(session_token) => match http_connection.try_logout(session_token).await {
                        Ok(_) => {
                            bot.edit_message_caption(
                                chat_id,
                                id)
                                .caption("You have successfully signed out of your account".to_owned())
                                .reply_markup(keyboard_to_main_menu())
                                .await?;
                        }
                        Err(e) => {
                            bot.edit_message_caption(chat_id, id)
                                .caption("Something went wrong on the server. We have successfully deleted your entry from the local database. Be sure to liquidate the session token in the application.").await?;
                        }
                    },
                    Err(e) => {
                        bot.edit_message_caption(
                            chat_id,
                            id
                        )
                            .caption("Your session token was not found, you continue to use without an account.")
                            .await?;
                    }
                }
            },
            "login" => {
                bot.edit_message_caption(chat_id,id).caption("
                                                 Please use the command.
                                               \n/login [YOUR PAIRING TOKEN]
                                               \nAfter this, you will be able to use this telegram bot in joint mode with your Cloudlet account.
                                               \n(You can get a pairing token in your account settings section in the Cloudlet app.)")
                    .reply_markup(keyboard_to_main_menu()).await?;
            },
            "use_token" => {
                bot.edit_message_caption(chat_id,id)
                    .caption("To use a temporary token issued by a Cloudlet user to download a file, use the command:
                                    \n/token [YOUR TOKEN]
                                    \n(Your token may expire early or be used a limited number of times)")
                    .reply_markup(keyboard_to_main_menu()).await?;
            }
            _ => {}
        }
    }
    respond(())
}

fn start_text() -> String {
    String::from("")
}

fn help_text() -> String {
    String::from("Starts a new Telegram bot")
}

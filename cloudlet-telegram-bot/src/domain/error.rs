#[derive(Debug)]
pub enum ErrorType {
    CantOpenFile,
    ReadError,
    WriteError,
    ParseError,
    NoParameters,
    DatabaseError,
    CAError,
    ClientBuildError,
    RequestError,
    NotFound,
    DatabaseColumnNotFound,
    DatabaseRowNotFound,
    QueryError,
}

pub struct Error {
    pub error_type: ErrorType,
    pub message: String,
}

impl Error {
    pub fn new(error_type: ErrorType, message: String) -> Self {
        Error {
            error_type,
            message,
        }
    }
}

impl std::fmt::Display for Error {
    fn fmt(&self, f: &mut std::fmt::Formatter) -> std::fmt::Result {
        write!(f, "{:?}: {}", self.error_type, self.message)
    }
}

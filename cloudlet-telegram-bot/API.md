# -> POST /auth/login
```
{
    "pair_token" : "..."
}
```
### <- RETURN
```
{
    "session_token" : "...",
}
```

# -> POST /auth/logout
```
{
    "session_token" : "..."
}
```
### <- RETURN
```
status code
```

# -> GET /token
```
{
    "token" : "..."
}
```
### <- RETURN
```
{
    "file_bytes" : "..."
}
```
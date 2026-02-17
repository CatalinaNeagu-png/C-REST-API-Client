# Project: REST API Client - Virtual Movie Library

## Scope
The objective of this project is to develop a CLI client in C that communicates with a REST API server to manage a virtual movie library. This client handles user authentication, library data access, and operations such as adding, deleting, and updating entries. The application simulates a real-world client-server system using HTTP protocols, cookies, and JWT tokens.

## Organization
The implementation is structured across several source files:
- **client.c**: The main application file containing the program's core logic. It handles user input from the terminal and dispatches calls to the corresponding functions.
- **helpers.c/.h**: Contains utility functions for socket management, server response parsing, and JWT token handling.
- **requests.c/.h**: Responsible for the actual generation of HTTP requests (GET, POST, PUT, DELETE). It automatically attaches necessary headers such as Host, Content-Length, and Authorization.
- **buffer.c/.h**: Manages reading server responses and constructing a complete buffer before processing begins.

## Implementation
The application opens a socket connection to the server and awaits user commands. For every command, the program verifies the current state (e.g., checking if the user is logged in or possesses an access token) and constructs the appropriate HTTP request to be sent to the server. Responses are parsed manually, and results are displayed on the screen in a clear format using "SUCCESS:" or "ERROR:" prefixes.

The server requires cookie-based authentication for sessions and JWT tokens for library access. The client is responsible for storing these values and applying them correctly to subsequent requests. The session cookie is automatically extracted from the login response and stored in a global variable, while the JWT token is managed via `store_jwt_token` and retrieved using `get_jwt_token`.

## Main Workflow Steps
1. Use the `login_admin` command to access administrative areas.
2. Manage users (add, delete, or view the list) using `add_user`, `delete_user`, and `get_users`.
3. Use `login` to authenticate as a standard user.
4. Execute `get_access` to obtain the JWT token required for library operations.
5. View, add, update, or delete movies and collections using specific library commands.
6. Use `logout` or `logout_admin` to end the session and invalidate stored data (cookies and tokens).

## Technical Observations
- **Manual JSON Handling**: The JSON structure for requests and responses is constructed and parsed manually according to specifications.
- **Dependency-Free**: No external libraries are used for JSON parsing; all values are extracted directly from strings.
- **Validation**: For every command, the program validates authentication status and input parameters. For example, before requesting movie details or deleting an entry, the system verifies the index validity and JWT access. If the input is invalid or authentication is missing, a corresponding "ERROR:" message is displayed.

## Client Commands
- `login_admin`
- `add_user`
- `get_users`
- `delete_user`
- `logout_admin`
- `login`
- `get_access`
- `get_movies`
- `get_movie`
- `add_movie`
- `delete_movie`
- `update_movie`
- `get_collections`
- `get_collection`
- `add_collection`
- `delete_collection`
- `add_movie_to_collection`
- `delete_movie_from_collection`
- `logout`
- `exit`
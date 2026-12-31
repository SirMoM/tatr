# serve: failed request should not stop the server

- STATUS: OPEN
- PRIORITY: 100
- TAGS: serve

`http_error` in `src/serve.c` calls `exit(1)`, so one bad request (or a
client that connects and closes at once) stops the whole server, and the
client gets no response.

It should write an error response (`HTTP/1.1 <code> ...`) to the client
and return, so the accept loop keeps serving. Only server-side failures
(`accept`, `close`) should stop `tatr serve`.

# serve: tasks loaded per request are never freed

- STATUS: OPEN
- PRIORITY: 100
- TAGS: serve

`load_tasks()` (src/task.c) keeps each task on the heap: the TASK.md
text (`String_Builder sb_content`, owned by `task_md_content`),
`strdup(id)`, and the `properties` and `parsed_tags` dynamic arrays, plus
the `Tasks` array itself. The CLI never frees them because it exits
right after; tatr has no function that frees a `Tasks` list.

`tatr serve` reloads per request, so each request leaks the whole
`tasks/` content. Options: a `free_tasks(Tasks*)` that walks the list, or
loading into temp storage so `temp_reset()` covers it (that touches
upstream code). tsoding's closed task 20260825-133942 discusses the same
concern.

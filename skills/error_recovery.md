keywords: read, search, inspect, folder, folders, memory
1. After each tool call, check whether the result reports an error.
2. Never repeat a failed call with the same arguments.
3. If read_file fails, call list_directory to find the correct name.
4. If memory_search returns nothing, retry once with a shorter query.
5. After two failed attempts, say what failed and do not invent a result.

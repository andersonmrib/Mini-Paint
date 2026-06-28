#pragma once

// Platform-specific helpers.

// Opens a native "Open File" dialog. Writes selected path into `buffer`.
// Returns true if a file was selected, false if the user cancelled or it failed.
bool open_file_dialog(char* buffer, int buffer_size);

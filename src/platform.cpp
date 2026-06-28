#include "platform.h"

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>

bool open_file_dialog(char* buffer, int buffer_size){
  OPENFILENAMEA ofn = {};
  ofn.lStructSize = sizeof(ofn);
  ofn.lpstrFilter = "Image files\0*.png;*.bmp;*.jpg;*.jpeg;*.tga;*.gif\0All files\0*.*\0";
  buffer[0] = '\0';
  ofn.lpstrFile = buffer;
  ofn.nMaxFile = (DWORD)buffer_size;
  ofn.lpstrTitle = "Open Image";
  ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
  return GetOpenFileNameA(&ofn) == TRUE;
}

#else

bool open_file_dialog(char*, int){ return false; }

#endif

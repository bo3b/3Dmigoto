// Included as part of resource.h so that the rc files pick up proper versions.
// Used by DirectX9.rc
// Used by DirectX11.rc
// Used by NVAPI.rc

// Used for embedded font resource for overlay
#define SPRITEFONT					256
#define IDR_COURIERBOLD				101
#define IDR_COURIERSMALL			102
#define IDR_ARIAL					103


// Actual version, name, copyright information that is built into the dlls.
// This is what an end-user will see when they look at dll properties.
// The VERSION_MAJOR, VERSION_MINOR, and VERSION_REVISION are hand edited when versions are to change.
// The VERSION_BUILD is automatically incremented for every Publish build via Github Actions.

#define VERSION_MAJOR               0
#define VERSION_MINOR               6
#define VERSION_REVISION            60
#define VERSION_BUILD               16

#define STRINGIZE2(s) #s
#define STRINGIZE(s) STRINGIZE2(s)

#define VER_FILE_VERSION            VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION, VERSION_BUILD
#define VER_FILE_VERSION_STR        STRINGIZE(VERSION_MAJOR)        \
                                    "." STRINGIZE(VERSION_MINOR)    \
                                    "." STRINGIZE(VERSION_REVISION) \
									"." STRINGIZE(VERSION_BUILD) \
 
#define VER_PRODUCTNAME_STR         "geo11/3Dmigoto"
#define VER_PRODUCT_VERSION         VER_FILE_VERSION
#define VER_PRODUCT_VERSION_STR     VER_FILE_VERSION_STR
#define VER_COPYRIGHT_STR           "Copyright (C) 2014-2024"
 
#ifdef _DEBUG
  #define VER_VER_DEBUG             VS_FF_DEBUG
#else
  #define VER_VER_DEBUG             0
#endif
 
#define VER_FILEOS                  VOS_NT_WINDOWS32
#define VER_FILEFLAGS               VER_VER_DEBUG
#define VER_FILETYPE                VFT_APP


#ifndef __obrender_version_h
#define __obrender_version_h

#define OB_RENDER_MAJOR_VERSION 3
#define OB_RENDER_MINOR_VERSION 6
#define OB_RENDER_MICRO_VERSION 1

#define OB_RENDER_CHECK_VERSION(major, minor, micro) \
    (OB_RENDER_MAJOR_VERSION > (major) || \
     (OB_RENDER_MAJOR_VERSION == (major) && OB_RENDER_MINOR_VERSION > (minor)) || \
     (OB_RENDER_MAJOR_VERSION == (major) && OB_RENDER_MINOR_VERSION == (minor) && OB_RENDER_MICRO_VERSION >= (micro)))

#endif

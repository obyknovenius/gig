#pragma once

#include <adwaita.h>
#include <gtk/gtk.h>
#include <webkit/webkit.h>

G_BEGIN_DECLS

typedef struct _GigAddressBar GigAddressBar;
typedef struct _GigAddressEntry GigAddressEntry;
typedef struct _GigApplication GigApplication;
typedef struct _GigFindBar GigFindBar;
typedef struct _GigFindEntry GigFindEntry;
typedef struct _GigFloatingBar GigFloatingBar;
typedef struct _GigHistoryDialog GigHistoryDialog;
typedef struct _GigHistoryService GigHistoryService;
typedef struct _GigHistoryVisit GigHistoryVisit;
typedef struct _GigSettings GigSettings;
typedef struct _GigTab GigTab;
typedef struct _GigWebView GigWebView;
typedef struct _GigWindow GigWindow;

typedef enum _GigOpenDisposition
{
  GIG_OPEN_DISPOSITION_NEW_FOREGROUND_TAB,
  GIG_OPEN_DISPOSITION_NEW_BACKGROUND_TAB,
  GIG_OPEN_DISPOSITION_NEW_WINDOW,
} GigOpenDisposition;

typedef enum _GigSecurityLevel
{
  GIG_SECURITY_LEVEL_UNKNOWN,
  GIG_SECURITY_LEVEL_INSECURE,
  GIG_SECURITY_LEVEL_SECURE
} GigSecurityLevel;

G_END_DECLS

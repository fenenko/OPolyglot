/*
 * Copyright 2026 Fenenko Oleksandr.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */


#include <wx/log.h>
#include "OPolyglot.h"
#include "OPolyglotEvent.h"
#include "Utils.h"
#include "Config.h"
#include <wx/clipbrd.h>
#include <wx/panel.h>
#include <wx/rawbmp.h>
#include <wx/menu.h>
#include <wx/toolbar.h>
#include "OPolyglotDownload.h"
#include "OPolyglotSettings.h"
#include "OPolyglotDialogError.h"
#include "OPolyglotEditTranslating.h"
#include "OPolyglotAbout.h"
#include <wx/xml/xml.h>
#include <wx/msgdlg.h>
#include <wx/stdpaths.h>
#include <wx/config.h>
#include <wx/display.h>
#include <wx/regex.h>
#include <wx/dcmemory.h>
#include <wx/uri.h>
#include <wx/sstream.h>
#include <wx/dcbuffer.h>
#include <wx/filedlg.h>
#include <wx/dir.h>
#include <wx/textdlg.h>
#include "LibOPolyglot.h"
#include <leptonica/allheaders.h>
#ifdef __WXMSW__
#include <windows.h>
#endif
#include <fpdfview.h>
#include <wx/arrimpl.cpp>
WX_DEFINE_OBJARRAY(OPolyglotArrayIdLine);
#include <wx/arrimpl.cpp>
WX_DEFINE_OBJARRAY(OPolyglotPdf);
#include <wx/arrimpl.cpp>
WX_DEFINE_OBJARRAY(OPolyglotPdfDraw);

#if __WXGTK__
	#include "../res/icon.xpm"
	#include <gio/gio.h>
	#include <gio/gunixfdlist.h>
	#include <gtk/gtk.h>
	#include <gdk/gdk.h>
	#include <poll.h>
#ifdef GDK_WINDOWING_X11
	#include <gdk/gdkx.h>
#endif

#ifdef GDK_WINDOWING_WAYLAND
	#include <gdk/gdkwayland.h>
#endif
#endif

#define OPOLYGLOT_THREAD_TYPE_SCREENSHOT	1
#define OPOLYGLOT_THREAD_TYPE_CLIPBOARD		2
#define OPOLYGLOT_THREAD_TYPE_SIMPLE		3
#define OPOLYGLOT_THREAD_TYPE_PDF			4

#define OPOLYGLOT_FPDF_ONE_POIINT			72

enum{
	TIMER_ID,
	TIMER_CLIPBOARD_TRANSLATION_ID,
	TIMER_START_SIMPLE_TRANSLATION_ID,
};


#if __WXGTK__
	static wxMutex 		mutex;
	static wxWindow		*parent;
	static wxString portalCopySession=wxEmptyString;
	static GDBusConnection *busCopyClipboard = NULL;
	static wxString portalClipboardValue=wxEmptyString;
	static bool	portalClipboardIsClosed=false;

static void on_response(GDBusConnection *conn,
                        const char *sender_name,
                        const char *object_path,
                        const char *interface_name,
						const char *signal_name,
                        GVariant *parameters,
                        gpointer user_data)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot.cpp::on_response"));
    uint32_t responce;
    GVariant *results;
    g_variant_get(parameters, "(u@a{sv})", &responce,  &results);

    // We only care about the request we issued
	if(responce == 0) {
		const gchar *uri = NULL;
		if(g_variant_lookup(results,"uri","&s",&uri))
		{
			OPOLYGLOT_MESSAGE(wxT("OPolyglot.cpp::on_response uri = %s"),uri);
			wxThreadEvent *event = new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_SCREENSHOT_FINISH);
			event->SetInt(1);
			event->SetString(wxString::FromUTF8(uri));
			wxQueueEvent(parent,event);
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot.cpp::on_response not received uri"));
		}
	} else if(responce == 1)
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot.cpp::on_response cancelled user"));
	} else
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot.cpp::on_response error capture screen"));
	}
    g_main_loop_quit(static_cast<GMainLoop *>(g_object_get_data(G_OBJECT(conn), "loop")));
}

static void
on_create_session_response(GDBusConnection *connection,
                           const gchar *sender_name,
                           const gchar *object_path,
                           const gchar *interface_name,
                           const gchar *signal_name,
                           GVariant *parameters,
                           gpointer user_data)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_create_session_response"));
    GVariant *results = NULL;
	gboolean response_code;


    g_variant_get(parameters, "(u@a{sv})",
                  &response_code, &results);

    if (response_code == 0) {
		const gchar *session_handle = NULL;
		if(g_variant_lookup(results,"session_handle","&s",&session_handle))
		{
			portalCopySession= wxString::FromUTF8(session_handle);
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::on_create_session_response Response did not contain session_handle"));
			portalCopySession = wxEmptyString;
		}
    }

    g_variant_unref(results);

    g_main_loop_quit(static_cast<GMainLoop *>(g_object_get_data(G_OBJECT(connection), "loop")));
}

static void
on_session_closed(GDBusConnection *connection,
                           const gchar *sender_name,
                           const gchar *object_path,
                           const gchar *interface_name,
                           const gchar *signal_name,
                           GVariant *parameters,
                           gpointer user_data)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_session_closed"));
	portalClipboardIsClosed = true;
}

static void
on_select_device_response(GDBusConnection *connection,
                           const gchar *sender_name,
                           const gchar *object_path,
                           const gchar *interface_name,
                           const gchar *signal_name,
                           GVariant *parameters,
                           gpointer user_data)
{
    bool *status = static_cast<bool *>(user_data);
	guint response_code;
    GVariant *results = NULL;

    g_variant_get(parameters, "(u@a{sv})",
                  &response_code, &results);
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_select_devices_response %d\n"),response_code);
	if(response_code)
	{
		*status = false;
	} else
	{
		*status = true;
	}

    g_variant_unref(results);
    g_main_loop_quit(static_cast<GMainLoop *>(g_object_get_data(G_OBJECT(connection), "loop")));
}

static void
on_start_response(GDBusConnection *connection,
            const gchar *sender_name,
            const gchar *object_path,
            const gchar *interface_name,
            const gchar *signal_name,
            GVariant *parameters,
            gpointer user_data)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_start_response"));
    guint response_code;
    GVariant *results;
    gboolean clipboard_enabled = FALSE;
    bool *status = static_cast<bool *>(user_data);

    g_variant_get(parameters, "(u@a{sv})", &response_code, &results);

    if (response_code == 0 &&
        g_variant_lookup(results, "clipboard_enabled", "b",
                         &clipboard_enabled) &&
        clipboard_enabled) {
		*status = true;
    } else if (response_code == 0) {
		*status = false;
		OPOLYGLOT_ERROR("OPolyglot::on_start_response clipboard disabled");
    } else {
		OPOLYGLOT_ERROR("OPolyglot::on_start_response Failed %u",response_code);
    }

    g_variant_unref(results);
    g_main_loop_quit(static_cast<GMainLoop *>(g_object_get_data(G_OBJECT(connection), "loop")));
}


static void on_selection_transfer_for_write_clipboard(
    GDBusConnection* connection,
    const gchar*,
    const gchar*,
    const gchar*,
    const gchar*,
    GVariant* parameters,
    gpointer user_data)
{
    const gchar* sessionHandle = nullptr;
    const gchar* mimeType = nullptr;
    guint32 serial = 0;
    g_variant_get(parameters, "(&o&su)", &sessionHandle, &mimeType, &serial);
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_selection_transfer_for_write_clipboard session=%s, mime=%s,serial=%u"),sessionHandle,mimeType,serial);
	
	GUnixFDList* fdList = nullptr;
	GError *error = nullptr;
	GVariant* reply = g_dbus_connection_call_with_unix_fd_list_sync(
			busCopyClipboard,
			"org.freedesktop.portal.Desktop",
			"/org/freedesktop/portal/desktop",
			"org.freedesktop.portal.Clipboard",
			"SelectionWrite",
			g_variant_new("(ou)", portalCopySession.utf8_str().data(), serial),
			G_VARIANT_TYPE("(h)"),
			G_DBUS_CALL_FLAGS_NONE,
			-1,        // без тайм-ауту
			nullptr,   // вхідний список FD
			&fdList,   // список отриманих FD
			nullptr,   // cancellable
			&error);
	if(reply)
	{
		gint32 handle = -1;
	    g_variant_get(reply, "(h)", &handle);
		g_variant_unref(reply);
		int fd = g_unix_fd_list_get(fdList, handle, &error);
		g_object_unref(fdList);
		if(0 <= fd)
		{
			
			const char* data = portalClipboardValue.utf8_str().data();
			std::size_t remaining = strlen(data);

			while (remaining > 0) {
				const ssize_t written = ::write(fd, data, remaining);

				if (written < 0) {
					if (errno == EINTR)
						continue;
					break;
				}

				data += written;
				remaining -= static_cast<std::size_t>(written);
			}
			close(fd);
			if(remaining != 0)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::on_selection_transfer_for_write_clipboard Failed to write fd"));
			}
			GVariant* reply = g_dbus_connection_call_sync(
					busCopyClipboard,
					"org.freedesktop.portal.Desktop",
					"/org/freedesktop/portal/desktop",
					"org.freedesktop.portal.Clipboard",
					"SelectionWriteDone",
					g_variant_new("(oub)", portalCopySession.utf8_str().data(), serial, remaining == 0),
					G_VARIANT_TYPE("()"),
					G_DBUS_CALL_FLAGS_NONE,
					-1,
					nullptr,
					&error);
			if(reply)
			{
				g_variant_unref(reply);
			} else
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::on_selection_transfer_for_write_clipboard Failed SelectionWriteDone: %s"),error->message);
				g_clear_error(&error);
			}
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::on_selection_transfer_for_write_clipboard Failed g_unix_fd_list_get: %s"),error->message);
			g_clear_error(&error);
		}

	} else
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::on_selection_transfer_for_write_clipboard Failed SelectionWrite: %s"),error->message);
		g_clear_error(&error);
	}
}

static void on_clipboard_selection_owner_changed(
    GDBusConnection* connection,
    const gchar*,
    const gchar*,
    const gchar*,
    const gchar*,
    GVariant* parameters,
    gpointer)
{
    const gchar* sessionHandle = nullptr;
    GVariant* options = nullptr;
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_clipboard_selection_owner_changed"));
    g_variant_get(parameters, "(&o@a{sv})", &sessionHandle, &options);

    gboolean isOwner = FALSE;
    g_variant_lookup(options, "session_is_owner", "b", &isOwner);

    // Якщо clipboard належить нашій сесії, читати його тут не потрібно.
    if (isOwner) {
        g_variant_unref(options);
        return;
    }

    GVariant* mimeTypes = g_variant_lookup_value(
        options, "mime_types", G_VARIANT_TYPE_STRING_ARRAY);

    g_variant_unref(options);

    if (!mimeTypes)
        return;

    bool hasText = false;
    gsize count = 0;
    const gchar** types = g_variant_get_strv(mimeTypes, &count);

    for (gsize i = 0; i < count; ++i) {
        if (g_strcmp0(types[i], "text/plain;charset=utf-8") == 0 ||
            g_strcmp0(types[i], "text/plain") == 0) {
            hasText = true;
            break;
        }
    }

    g_free(types);
    g_variant_unref(mimeTypes);

    if (!hasText)
        return;

    const gchar* mimeType = "text/plain;charset=utf-8";
    GUnixFDList* fdList = nullptr;
    GError* error = nullptr;

    GVariant* reply = g_dbus_connection_call_with_unix_fd_list_sync(
        connection,
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Clipboard",
        "SelectionRead",
        g_variant_new("(os)", portalCopySession.utf8_str().data(), mimeType),
        G_VARIANT_TYPE("(h)"),
        G_DBUS_CALL_FLAGS_NONE,
        -1,
        nullptr,
        &fdList,
        nullptr,
        &error);

    if (!reply) {
        g_printerr("SelectionRead failed: %s\n",
                   error ? error->message : "unknown error");
        g_clear_error(&error);
        return;
    }

    gint32 handle = -1;
    g_variant_get(reply, "(h)", &handle);

    int fd = g_unix_fd_list_get(fdList, handle, &error);
    g_variant_unref(reply);
    g_object_unref(fdList);

    if (fd < 0) {
        g_printerr("Could not get clipboard FD: %s\n",
                   error ? error->message : "unknown error");
        g_clear_error(&error);
        return;
    }

	std::string text;
    char buffer[4096];
    ssize_t n = 0;
_on_clipboard_selection_owner_changed:
	portalClipboardValue = wxEmptyString;
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::on_clipboard_selection_owner_changed"));
    while ((n = ::read(fd, buffer, sizeof(buffer))) > 0) {
		text.append(buffer, static_cast<std::size_t>(n));

    }

    if (n < 0)
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::on_clipboard_selection_owner_changed Reading clipboard FD failed %s"),strerror(errno));
		if(errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
		{
			pollfd pfd{};
		    pfd.fd = fd;
		    pfd.events = POLLIN;
			::poll(&pfd,1,3000);
			goto _on_clipboard_selection_owner_changed;
		}
	}

    close(fd);
	portalClipboardValue = wxString::FromUTF8(text);
}

static void PortalInit(wxWindow *w)
{
	wxMutexLocker lock(mutex);
	parent = w;
}

static void portalStartWriteClipboard()
{
	OPOLYGLOT_MESSAGE("OPolyglot::portalStartWriteClipboard\n--------------\n%s",portalClipboardValue);
	GVariantBuilder options;
	g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
	GError *error = NULL;
	const gchar* mimeTypes[] = {
		"text/plain;charset=utf-8",
		nullptr
	};
	g_variant_builder_add(
			&options,
			"{sv}",
			"mime_types",
			g_variant_new_strv(mimeTypes, -1));
	GVariant* reply = g_dbus_connection_call_sync(
			busCopyClipboard,
			"org.freedesktop.portal.Desktop",
			"/org/freedesktop/portal/desktop",
			"org.freedesktop.portal.Clipboard",
			"SetSelection",
			g_variant_new("(o@a{sv})",
				portalCopySession.utf8_str().data(),
				g_variant_builder_end(&options)),
			nullptr, // відповідь — порожній tuple
			G_DBUS_CALL_FLAGS_NONE,
			-1,
			nullptr,
			&error);
	if(!reply)
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::portalStartWriteClipboard Failed  SetSelection: %s"),error->message);
		g_clear_error(&error);
	} else
	{
		g_variant_unref(reply);
	}
}

static bool portalHasClipboardInterface(GError** error)
{
    GDBusConnection* bus =
        g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, error);
    if (!bus)
        return false;

    GVariant* reply = g_dbus_connection_call_sync(
        bus,
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.DBus.Introspectable",
        "Introspect",
        nullptr,
        G_VARIANT_TYPE("(s)"),
        G_DBUS_CALL_FLAGS_NONE,
        3000,
        nullptr,
        error);

    g_object_unref(bus);

    if (!reply)
        return false;

    const gchar* xml = nullptr;
    g_variant_get(reply, "(&s)", &xml);

    GDBusNodeInfo* node = g_dbus_node_info_new_for_xml(xml, error);
    const bool found =
        node &&
        g_dbus_node_info_lookup_interface(
            node, "org.freedesktop.portal.Clipboard") != nullptr;

    if (node)
        g_dbus_node_info_unref(node);
    g_variant_unref(reply);

    return found;
}

static bool portalHasScreenshotInterface(GError** error)
{
    GDBusConnection* bus =
        g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, error);
    if (!bus)
        return false;

    GVariant* reply = g_dbus_connection_call_sync(
        bus,
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.DBus.Introspectable",
        "Introspect",
        nullptr,
        G_VARIANT_TYPE("(s)"),
        G_DBUS_CALL_FLAGS_NONE,
        3000,
        nullptr,
        error);

    g_object_unref(bus);

    if (!reply)
        return false;

    const gchar* xml = nullptr;
    g_variant_get(reply, "(&s)", &xml);

    GDBusNodeInfo* node = g_dbus_node_info_new_for_xml(xml, error);
    const bool found =
        node &&
        g_dbus_node_info_lookup_interface(
            node, "org.freedesktop.portal.Screenshot") != nullptr;

    if (node)
        g_dbus_node_info_unref(node);
    g_variant_unref(reply);

    return found;
}

#endif




OPolyglotIdLine::OPolyglotIdLine(wxString &id,int start,int end)
{
	idText = id;
	startLine = start;
	endLine = end;
}

int OPolyglotIdLine::GetStart()
{
	return startLine;
}


int OPolyglotIdLine::GetEnd()
{
	return endLine;
}


wxString OPolyglotIdLine::GetId()
{
	return idText;
}

int OPolyglotGetZoomMulFactor(wxString value)
{
	if(value.IsSameAs(wxS("100%")))
	{
		return 1;
	} else
	{
		if(value.IsSameAs(wxS("75%")))
		{
			return 3;
		} else
		{
			if(value.IsSameAs(wxS("50%")))
			{
				return 1;
			} else
			{
				if(value.IsSameAs(wxS("150%")))
				{
					return 3;
				} else
				{
					if(value.IsSameAs(wxS("200%")))
					{
						return 2;
					}
				}
			}

		}
	}
	OPOLYGLOT_ERROR(wxT("OPolyglot::OPolyglotGetZoomMulFactor not finded %s"),value);
	return 0;
}


int OPolyglotGetZoomDivFactor(wxString value)
{
	if(value.IsSameAs(wxS("100%")))
	{
		return 1;
	} else
	{
		if(value.IsSameAs(wxS("75%")))
		{
			return 4;
		} else
		{
			if(value.IsSameAs(wxS("50%")))
			{
				return 2;
			} else
			{
				if(value.IsSameAs(wxS("150%")))
				{
					return 2;
				} else
				{
					if(value.IsSameAs(wxS("200%")))
					{
						return 1;
					}
				}
			}

		}
	}
	OPOLYGLOT_ERROR(wxT("OPolyglot::OPolyglotGetZoomDivFactor not finded %s"),value);
	return 0;
}

OPolyglotPdfPage::OPolyglotPdfPage(int width,int height)
{
	size = wxSize(width,height);
	memDC = nullptr;
}

bool OPolyglotPdfPage::IsCached()
{
	return !IS_NULLPTR(memDC);
}

void OPolyglotPdfPage::ConvertFPDFToBitmap(void *fpdfBitmap,wxBitmap &bitmap)
{
	wxNativePixelData data(bitmap);
	wxNativePixelData::Iterator p(data);
	uint8_t *buffer = static_cast<uint8_t *>(FPDFBitmap_GetBuffer(static_cast<FPDF_BITMAP>(fpdfBitmap)));
	p.MoveTo(data,0,0);
	for(int iy = 0;iy < size.GetHeight();iy++)
	{
		wxNativePixelData::Iterator rowStart = p;
		for(int ix =0; ix < size.GetWidth();++ix,++p)
		{
			int src = iy*FPDFBitmap_GetStride(static_cast<FPDF_BITMAP>(fpdfBitmap))+ix*3;
			p.Red() = buffer[src+2];
			p.Green() = buffer[src+1];
			p.Blue() = buffer[src];
		}
		p = rowStart;
		p.OffsetY(data,1);
	}
}

bool OPolyglotPdfPage::SetCached(void *fpdfBitmap)
{
	OPOLYGLOT_DEBUG(wxT("OPolyglotPdfPage::SetCached %p"),fpdfBitmap);
	if(!IS_NULLPTR(memDC))
	{
		return true;
	}
	bitmap =wxBitmap(size.GetWidth(),size.GetHeight());
	ConvertFPDFToBitmap(fpdfBitmap,bitmap);
	memDC = new wxMemoryDC();
	memDC->SelectObject(bitmap);
	if(!memDC->IsOk())
	{
		OPOLYGLOT_ERROR(wxT("OPolyglotPdfPage::SetCached failed create memDC"));
		return false;
	}
	return true;
}

void OPolyglotPdfPage::ClearCached()
{
	memDC->SelectObject(wxNullBitmap);
	delete memDC;
	memDC = nullptr;
	bitmap = wxBitmap();
}

wxSize OPolyglotPdfPage::GetSize()
{
	return size;
}

wxMemoryDC* OPolyglotPdfPage::GetMemoryDC()
{
	return memDC;
}


OPolyglotPdfPage::~OPolyglotPdfPage()
{
	if(!IS_NULLPTR(memDC))
	{
		delete memDC;
		memDC = nullptr;
	}
}

OPolyglotPdfPageDraw::OPolyglotPdfPageDraw(int x,int y,int width,int height,int xSrc,int ySrc)
{
	position = wxPoint(x,y);
	source = wxPoint(xSrc,ySrc);
	size = wxSize(width,height);
}

wxPoint OPolyglotPdfPageDraw::GetPosition()
{
	return position;
}

wxSize OPolyglotPdfPageDraw::GetSize()
{
	return size;
}

wxPoint OPolyglotPdfPageDraw::GetSourcePosition()
{
	return source;
}

OPolyglot::OPolyglot(wxEvtHandler *handler) 
	: GuiOPolyglot(NULL) , wxThreadHelper() 
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot"));
#ifdef __WXMSW__
	SetIcon(wxIcon("MAINICON"));
#else
	SetIcon(wxICON(icon));
#endif

	wxBitmap copyIcon = wxArtProvider::GetBitmap(wxART_COPY, wxART_BUTTON);
	wxBitmap clearIcon = wxArtProvider::GetBitmap(wxART_DELETE,wxART_BUTTON,copyIcon.GetSize());
	buttonCopySimple->SetBitmap(copyIcon);
	buttonClearTranslation->SetBitmap(clearIcon);
	buttonCopyTranslation->SetBitmap(copyIcon);
	this->handler = handler;
	wxDisplay display(this);
	wxRect geom = display.GetGeometry();
	wxSize s = this->GetSize();
	timerClipboardTranslation = new wxTimer(this,TIMER_CLIPBOARD_TRANSLATION_ID);
	timerStartSimpleTranslation = new wxTimer(this,TIMER_START_SIMPLE_TRANSLATION_ID);
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}

	wxPoint pos((geom.width - s.GetWidth())/2,64);
	this->SetPosition(pos);
	this->Bind(wxEVT_COMMAND_OPOLYGLOT_SCREENSHOT_FINISH,&OPolyglot::OnScreenshot,this);
	this->Bind(wxEVT_TIMER,wxTimerEventHandler(OPolyglot::OnTimeCheckClipboard),this,TIMER_CLIPBOARD_TRANSLATION_ID);
	this->Bind(wxEVT_TIMER,wxTimerEventHandler(OPolyglot::OnTimeStartSimpleTranslation),this,TIMER_START_SIMPLE_TRANSLATION_ID);
	this->Bind(wxEVT_COMMAND_OPOLYGLOT_EXIT,&OPolyglot::OnFinishEditingTranslate,this);

	this->ScanLanguageFrom();
	this->ScanLanguageTo();
	if( (0 == this->LanguageFrom->GetCount())||(0 == this->LanguageTo->GetCount()))
	{
		this->Bind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseDownloadLanguage,this);
		OPolyglotDownloadLanguage *frameDownload = new OPolyglotDownloadLanguage(this);
		//this->Bind(wxEVT_COMMAND_OPOLYGLOT_SETUP,&OPolyglot::OnFinishSetupLanguages,this);
		wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
		frameDownload->Show();
		child = static_cast<wxWindow *>(frameDownload);
		//Show(false);
	}
	notebookTranslator->Show(false);
	textViewTranslate->Clear();
	textViewTranslate->SetLexer(wxSTC_LEX_CONTAINER);
	textViewTranslate->AnnotationClearAll();
	textViewTranslate->SetWrapMode( wxSTC_WRAP_WORD);
	textViewTranslate->SetLayoutCache(wxSTC_CACHE_DOCUMENT);
	textViewTranslate->SetEndAtLastLine(false);
	textViewTranslate->Bind(wxEVT_STC_DOUBLECLICK,&OPolyglot::OnDoubleClickViewTranslate,this);
	FPDF_InitLibrary();
	documentViewPDF->SetBackgroundStyle(wxBG_STYLE_PAINT);
	documentViewPDF->Bind(wxEVT_PAINT,&OPolyglot::OnPaintPDF,this);
	currentPagePDF->Bind(wxEVT_SPINCTRL,&OPolyglot::OnSetCurrentPagePDF,this);
	this->Bind(wxEVT_CHAR_HOOK,&OPolyglot::OnKeyPDF,this);
	currentPagePDF->Show(false);
	staticTextOf->Show(false);
	allCountPagePDF->Show(false);
	DocumentZoomPDF->Show(false);
	InvertColorOCRPDF->Show(false);
	OnlyOCRPDF->Show(false);
	vScrollPDF->Show(false);
	hScrollPDF->Show(false);
	MainVBox->Fit(this);
	MainVBox->Layout();
	vBoxPDF2->Layout();
	hBoxPDF->Layout();
	this->SetWindowStyle(this->GetWindowStyle()&(~wxRESIZE_BORDER));

	this->Layout();
	this->Show();
#if __WXGTK__
	GError* error = nullptr;
    flagCopyClipboardOnlyPortal = portalHasClipboardInterface(&error);
    if (error) {
		OPOLYGLOT_ERROR("OPolyglot not check portal %s",error->message);
        g_error_free(error);
    } else
	{
		OPOLYGLOT_MESSAGE(wxT("OPolyglot portal has clipboard interface %s"),OPOLYGLOT_BOOL_TO_STRING(flagCopyClipboardOnlyPortal));
	}
    flagCreateScreenshotOnlyPortal = portalHasScreenshotInterface(&error);
    if (error) {
		OPOLYGLOT_ERROR("OPolyglot not check portal %s",error->message);
        g_error_free(error);
    } else
	{
		OPOLYGLOT_MESSAGE(wxT("OPolyglot portal has screenshot interface %s"),OPOLYGLOT_BOOL_TO_STRING(flagCreateScreenshotOnlyPortal));
	}
#endif
#if __WXMSW__
	flagCopyClipboardOnlyPortal = false;
	flagCreateScreenshotOnlyPortal = false;
#endif
	if(flagCreateScreenshotOnlyPortal)
	{
#if __WXGTK__
		OPOLYGLOT_MESSAGE(wxT("OPolyglot use libportal to capture the screen"));
		PortalInit(this);
		//PortalTakeScreenshot(this);
#else
		OPOLYGLOT_ERROR(wxT("OPolyglot not supported screen capture"));
		OPolyglotDialogError dlgErr(this,wxS("OPolyglot not supported screen capture"));
#endif
	} else
	{
		OPOLYGLOT_MESSAGE(wxT("OPolyglot available screen capture"));
	}

	oldValueClipboard = wxEmptyString;
	LoadXML();
}



OPolyglot::~OPolyglot()
{
	OPOLYGLOT_MESSAGE(wxT("~OPolyglot"));
#ifdef __WXGTK__
	if(!IS_NULLPTR(busCopyClipboard))
	{
		GError* error = nullptr;
		GVariant* reply = g_dbus_connection_call_sync(
				busCopyClipboard,
				"org.freedesktop.portal.Desktop",
				portalCopySession.utf8_str().data(),                     
				"org.freedesktop.portal.Session",
				"Close",
				g_variant_new("()"),                   
				G_VARIANT_TYPE("()"),                  
				G_DBUS_CALL_FLAGS_NONE,
				-1,
				nullptr,
				&error);

		if (!reply) {
			if(error->message)
			{
				OPOLYGLOT_ERROR(wxT("~OPolyglot Session.Close failed: %s"),error->message);
			}
			g_clear_error(&error);
		} else
		{
			g_variant_unref(reply);
		}
		g_object_unref(busCopyClipboard);
		busCopyClipboard = NULL;
	}
#endif
	if(!IS_NULLPTR(pdfDoc))
	{
		FPDF_CloseDocument(static_cast<FPDF_DOCUMENT>(pdfDoc));
	}
	if(!IS_NULLPTR(child))
	{
		child->Destroy();
	}
	FPDF_DestroyLibrary();
	delete LanguageFrom;
	delete timerClipboardTranslation;
	delete timerStartSimpleTranslation;
}


void OPolyglot::OnTimeCheckClipboard(wxTimerEvent& event)
{
	wxString dataToTranslate = wxEmptyString;
	if(flagCopyClipboardOnlyPortal)
	{
#ifdef __WXGTK__
		if(portalClipboardIsClosed)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeCheckClipboard Session clipboard is Closed %s"),portalCopySession);
			timerClipboardTranslation->Stop();
			checkClipboardTranslation->SetValue(false);
			if(!IS_NULLPTR(busCopyClipboard))
			{
				GError* error = nullptr;
				GVariant* reply = g_dbus_connection_call_sync(
						busCopyClipboard,
						"org.freedesktop.portal.Desktop",
						portalCopySession.utf8_str().data(),                     
						"org.freedesktop.portal.Session",
						"Close",
						g_variant_new("()"),                   
						G_VARIANT_TYPE("()"),                  
						G_DBUS_CALL_FLAGS_NONE,
						-1,
						nullptr,
						&error);

				if (!reply) {
					OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Session.Close failed: %s"),error->message);
					g_clear_error(&error);
				} else
				{
					g_variant_unref(reply);
				}
				g_object_unref(busCopyClipboard);
				busCopyClipboard = NULL;
			}
			portalCopySession = wxEmptyString;
		} else
		{
			if(portalClipboardValue != oldValueClipboard)
			{
				oldValueClipboard = portalClipboardValue;
				dataToTranslate = oldValueClipboard;
			}
		}
#else
#endif
	} else
	{
		if(wxTheClipboard->Open())	
		{
			if(wxTheClipboard->IsSupported(wxDF_TEXT))
			{
				wxTextDataObject data;
				wxTheClipboard->GetData(data);
				if(data.GetText() != oldValueClipboard)
				{
					oldValueClipboard = data.GetText();
					dataToTranslate = oldValueClipboard;
				}
			}
			wxTheClipboard->Close();
		} else
		{
			timerClipboardTranslation->Stop();
			checkClipboardTranslation->SetValue(false);
			checkClipboardTranslation->Enable(false);
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeCheckClipboard error opening the clipboard"));
			OPolyglotDialogError msg(this,wxString::Format(wxT("%s"),_("error opening the clipboard")));
		}
	}
	if(!dataToTranslate.IsEmpty())
	{

		this->Enable(false);
		OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnTimeCheckClipboard start clipboard translation"));
		this->Raise();

		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
		progress = new OPolyglotDialogProgress(this,_("Translating..."));
		progress->Show();
		timerClipboardTranslation->Stop();
		typeThreadOPolyglot = OPOLYGLOT_THREAD_TYPE_CLIPBOARD;
		if((IS_NULLPTR(GetThread()))||(!(GetThread()->IsRunning())))
		{
			if(CreateThread(wxTHREAD_JOINABLE) != wxTHREAD_NO_ERROR)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeCheckClipboard could not create the worker thread!"));
				OPolyglotDialogError msg(this,_("Could not create the worker thread!"));
				return;
			}
			OPOLYGLOT_DEBUG(wxT("OPolyglot::OnTimeCheckClipboard thread created"));
			if(GetThread()->Run() != wxTHREAD_NO_ERROR)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeCheckClipboard could not run the worker thread!"));
				OPolyglotDialogError msg(this,_("Could not run the worker thread!"));
				return;
			}
			OPOLYGLOT_DEBUG(wxT("OPolyglot::OnTimeCheckClipboard thread runing"));
		}  else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeCheckClipboard thread is running"));
		}
	}
}

void OPolyglot::OnClipboardTranslator(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation(%s)"),OPOLYGLOT_BOOL_TO_STRING(checkClipboardTranslation->GetValue()));
	if(checkClipboardTranslation->GetValue())
	{
		if(flagCopyClipboardOnlyPortal)
		{
#if __WXGTK__
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation using portal for access to clipboard"));
			GError* error = nullptr;
			busCopyClipboard = g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,&error);
			if(!busCopyClipboard)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Session bus: %s\n"),error->message);
				checkClipboardTranslation->Enable(false);
				g_error_free(error);
			} else
			{
				gchar *uuid = g_uuid_string_random();
				g_strdelimit(uuid,"-",'_');
				const gchar *unique_name = g_dbus_connection_get_unique_name(busCopyClipboard);
				gchar *sender = g_strdup(unique_name+1);
				g_strdelimit(sender,".",'_');
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation %s %s"),sender,uuid);
				GVariantBuilder options;
				g_variant_builder_init(&options,G_VARIANT_TYPE("a{sv}"));
				g_variant_builder_add(&options,"{sv}","handle_token",
						g_variant_new_string(sender));
				g_variant_builder_add(&options,"{sv}","session_handle_token",
						g_variant_new_string(uuid));
				g_free(sender);
				g_free(uuid);
				GError *err = nullptr;
				GMainLoop *loop = g_main_loop_new(NULL,FALSE);
				GVariant *reply = g_dbus_connection_call_sync(
						busCopyClipboard,
						"org.freedesktop.portal.Desktop",
						"/org/freedesktop/portal/desktop",
						"org.freedesktop.portal.RemoteDesktop",
						"CreateSession",
						g_variant_new("(a{sv})", &options),
						G_VARIANT_TYPE("(o)"),
						G_DBUS_CALL_FLAGS_NONE,
						-1,
						NULL,
						&err);
				if(reply)
				{
					const gchar *returned_path = nullptr;
					g_variant_get(reply,"(&o)",&returned_path);
					guint subscription_id = g_dbus_connection_signal_subscribe(
							busCopyClipboard,
							"org.freedesktop.portal.Desktop",
							"org.freedesktop.portal.Request",
							"Response",
							returned_path,
							NULL,
							G_DBUS_SIGNAL_FLAGS_NONE,
							on_create_session_response,
							NULL,
							NULL);
					g_object_set_data(G_OBJECT(busCopyClipboard), "loop", loop);
					g_main_loop_run(loop);
					g_dbus_connection_signal_unsubscribe(busCopyClipboard, subscription_id);
					g_variant_unref(reply);
					g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
					reply = g_dbus_connection_call_sync(
							busCopyClipboard,
							"org.freedesktop.portal.Desktop",
							"/org/freedesktop/portal/desktop",
							"org.freedesktop.portal.Clipboard",
							"RequestClipboard",
							g_variant_new("(o@a{sv})",
								portalCopySession.utf8_str().data(),
								g_variant_builder_end(&options)),
							G_VARIANT_TYPE("()"),
							G_DBUS_CALL_FLAGS_NONE,
							-1,
							NULL,
							&err);
					if(reply)
					{
						g_variant_unref(reply);
						uuid = g_uuid_string_random();
						g_strdelimit(uuid,"-",'_');
						g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
						g_variant_builder_add(&options, "{sv}", "handle_token",
								g_variant_new_string(uuid));
						g_variant_builder_add(&options, "{sv}", "types",
								g_variant_new_uint32(1 | 2));
						g_free(uuid);
						reply = g_dbus_connection_call_sync(
								busCopyClipboard,
								"org.freedesktop.portal.Desktop",
								"/org/freedesktop/portal/desktop",
								"org.freedesktop.portal.RemoteDesktop",
								"SelectDevices",
								g_variant_new("(o@a{sv})",
									portalCopySession.utf8_str().data(),
									g_variant_builder_end(&options)),
								G_VARIANT_TYPE("(o)"),   /* повертається шлях Request */
								G_DBUS_CALL_FLAGS_NONE,
								-1,
								NULL,
								&err);
						if(reply)
						{
							const gchar *returned_path = nullptr;
							g_variant_get(reply,"(&o)",&returned_path);
							bool status_select_device = false;
							subscription_id = g_dbus_connection_signal_subscribe(
									busCopyClipboard,
									"org.freedesktop.portal.Desktop",
									"org.freedesktop.portal.Request",
									"Response",
									returned_path,
									NULL,
									G_DBUS_SIGNAL_FLAGS_NONE,
									on_select_device_response,
									&status_select_device,
									NULL);
							g_object_set_data(G_OBJECT(busCopyClipboard),"loop",loop);
							g_main_loop_run(loop);
							g_dbus_connection_signal_unsubscribe(busCopyClipboard, subscription_id);
							g_variant_unref(reply);
							uuid = g_uuid_string_random();
							g_strdelimit(uuid,"-",'_');
							g_variant_builder_init(&options, G_VARIANT_TYPE("a{sv}"));
							g_variant_builder_add(&options, "{sv}", "handle_token",
									g_variant_new_string(uuid));
							g_free(uuid);
							wxString xid = wxEmptyString;
							GdkDisplay *display = gdk_display_get_default();

							if (GDK_IS_WAYLAND_DISPLAY(display)) {
								OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation wayland "));
							} else if (GDK_IS_X11_DISPLAY(display)) {
								OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation X11/XWayland"));
#ifdef GDK_WINDOWING_X11
								GtkWidget* widget = GTK_WIDGET(this->GetHandle());

								if (gtk_widget_get_realized(widget))
								{
									GdkWindow* gdkWindow = gtk_widget_get_window(widget);
									if (gdkWindow)
									{

										GdkDisplay* display = gdk_window_get_display(gdkWindow);
										if (GDK_IS_X11_DISPLAY(display))
										{
											xid = wxString::Format(wxT("x11:%lx"),GDK_WINDOW_XID(gdkWindow));
										}
									}
								}

#else
#error					"Failed compiling create xid"
#endif
							}
							OPOLYGLOT_MESSAGE(wxT("OPolyglot xid:%s"),xid);
							reply = g_dbus_connection_call_sync(
									busCopyClipboard,
									"org.freedesktop.portal.Desktop",
									"/org/freedesktop/portal/desktop",
									"org.freedesktop.portal.RemoteDesktop",
									"Start",
									g_variant_new("(os@a{sv})",
										portalCopySession.utf8_str().data(),
										xid.utf8_str().data(),  
										g_variant_builder_end(&options)),
									G_VARIANT_TYPE("(o)"),
									G_DBUS_CALL_FLAGS_NONE,
									-1,
									NULL,
									&err);
							if(reply)
							{

								const gchar *returned_path = nullptr;
								g_variant_get(reply,"(&o)",&returned_path);
								bool status_clipboard_enable = false;
								OPOLYGLOT_MESSAGE(wxT("OPolyglot %s"),returned_path);
								subscription_id = g_dbus_connection_signal_subscribe(
										busCopyClipboard,
										"org.freedesktop.portal.Desktop",
										"org.freedesktop.portal.Request",
										"Response",
										returned_path,
										NULL,
										G_DBUS_SIGNAL_FLAGS_NONE,
										on_start_response,
										&status_clipboard_enable,
										NULL);
								g_object_set_data(G_OBJECT(busCopyClipboard),"loop",loop);
								g_main_loop_run(loop);
								g_dbus_connection_signal_unsubscribe(busCopyClipboard, subscription_id);
								g_variant_unref(reply);
								g_main_loop_unref(loop);
								if(status_clipboard_enable)
								{
									portalClipboardIsClosed = false;
									g_dbus_connection_signal_subscribe(
											busCopyClipboard,
											"org.freedesktop.portal.Desktop",
											"org.freedesktop.portal.Clipboard",
											"SelectionTransfer",
											"/org/freedesktop/portal/desktop",
											nullptr, // не фільтруємо за session_handle на рівні підписки
											G_DBUS_SIGNAL_FLAGS_NONE,
											on_selection_transfer_for_write_clipboard,
											nullptr,
											nullptr);
									g_dbus_connection_signal_subscribe(
											busCopyClipboard,
											"org.freedesktop.portal.Desktop",
											"org.freedesktop.portal.Clipboard",
											"SelectionOwnerChanged",
											"/org/freedesktop/portal/desktop",
											nullptr,
											G_DBUS_SIGNAL_FLAGS_NONE,
											on_clipboard_selection_owner_changed,
											nullptr,
											nullptr);
									g_dbus_connection_signal_subscribe(
											busCopyClipboard,
											"org.freedesktop.portal.Desktop",
											"org.freedesktop.portal.Session",
											"Closed",
											portalCopySession.utf8_str().data(),
											NULL,
											G_DBUS_SIGNAL_FLAGS_NONE,
											on_session_closed,
											NULL,
											NULL);

									if(portalCopySession.IsEmpty())
									{
										OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Failed creating session"));
										checkClipboardTranslation->Enable(false);
										OPolyglotDialogError dlgErr(this,wxS("OPolyglot Failed creating session"));

									}
									OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation Session copy clipboard %s"),portalCopySession);
								} else
								{
									OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Failed access to clipboard"));
									checkClipboardTranslation->SetValue(false);
									portalCopySession = wxEmptyString;
								}
							} else
							{
								OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Failed Start %s"),err->message);
								checkClipboardTranslation->Enable(false);
								portalCopySession = wxEmptyString;
							}
						} else
						{
							OPOLYGLOT_ERROR("OPolyglot::OnClipboardTranslation Failed SelectDevices %s",err->message);
							checkClipboardTranslation->Enable(false);
							portalCopySession = wxEmptyString;
						}
					} else
					{
						OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Failed RequestClipboard %s"),err->message);
						checkClipboardTranslation->Enable(false);
						portalCopySession = wxEmptyString;
					}
				} else
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Failed CreatedSession %s"),err->message);
					checkClipboardTranslation->Enable(false);
					portalCopySession = wxEmptyString;
				}
			}
#else
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation not supported copy clipboard"));
			OPolyglotDialogError dlgErr(this,wxS("OPolyglot not supported copy clipboard"));
#endif
		} else
		{
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClipboardTranslation available clipboard"));
		}
		timerClipboardTranslation->Start(1500);
	} else
	{
		timerClipboardTranslation->Stop();
#ifdef __WXGTK__
		if(!IS_NULLPTR(busCopyClipboard))
		{
			GError* error = nullptr;
			GVariant* reply = g_dbus_connection_call_sync(
					busCopyClipboard,
					"org.freedesktop.portal.Desktop",
					portalCopySession.utf8_str().data(),                     
					"org.freedesktop.portal.Session",
					"Close",
					g_variant_new("()"),                   
					G_VARIANT_TYPE("()"),                  
					G_DBUS_CALL_FLAGS_NONE,
					-1,
					nullptr,
					&error);

			if (!reply) {
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnClipboardTranslation Session.Close failed: %s"),error->message);
				g_clear_error(&error);
			} else
			{
				g_variant_unref(reply);
			}
			g_object_unref(busCopyClipboard);
			busCopyClipboard = NULL;
		}
#endif
	}
}

void OPolyglot::OnMenuSetup( wxCommandEvent& event )
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnMenuSetup"));
	this->Bind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseSetup,this);
	this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	OPolyglotSettings *setup = new OPolyglotSettings(this);
	setup->Show();
	child = static_cast<wxWindow *>(setup);
	//this->Show(false);
	wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
}

void OPolyglot::OnMenuAbout( wxCommandEvent& event )
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnMenuAbout"));
	this->Bind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseAbout,this);
	this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	OPolyglotAbout *about = new OPolyglotAbout(this);
	about->Show();
	//this->Show(false);
	child = static_cast<wxWindow *>(about);
	wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	//wxQueueEvent(handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_ABOUT));
}

void OPolyglot::OnCaptureScreen(wxCommandEvent& event)
{
	this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	this->Lower();
	this->Update();
	{
		int w,h;
		wxSafeYield();
		if((!flagCreateScreenshotOnlyPortal))
		{
			OPOLYGLOT_MESSAGE(wxT("OnCaptureScreen(%dx%d)"),w,h);
			wxScreenDC dc;
			dc.GetSize(&w,&h);
			wxBitmap bitmap(w,h);
			wxMemoryDC memDC;
			memDC.SelectObject(bitmap);
			memDC.Blit(0,0,w,h,&dc,0,0);
			memDC.SelectObject(wxNullBitmap);
			wxString fileName = wxString::Format(wxS("%s%s%s"),wxFileName::GetTempDir(),wxString(wxFileName::GetPathSeparator()),wxT("screen.png"));
			OPOLYGLOT_DEBUG(wxT("OPolyglot::OnCaptureScreen screenshot %s"),fileName);
			if(!bitmap.SaveFile(fileName,wxBITMAP_TYPE_PNG))
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnCaptureScreen not save screenshot %s"),fileName);
				OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("error saving screenshot"),fileName));
				return;
			}
			wxThreadEvent *event = new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_SCREENSHOT_FINISH);
			event->SetInt(-1);
			event->SetString(fileName);
			wxQueueEvent(this,event);
		} else
		{
			OPOLYGLOT_MESSAGE(wxT("OnCaptureScreen using libportal"));
#ifdef __WXGTK__
			//PortalTakeScreenshot(this);
			GError *err = nullptr;
			GDBusConnection *conn = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &err);
			if (!conn) {
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnCaptureScreen Failed to connect to session bus: %s"),err->message);
				return ;
			}
			gchar *uuid = g_uuid_string_random();
			g_strdelimit(uuid, "-", '_');
			gchar *token = g_strdup_printf("OPolyglot_%s", uuid);
			g_free(uuid);
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen token %s"),token);
			const gchar *unique_name = g_dbus_connection_get_unique_name(conn);
			gchar *sender = g_strdup(unique_name+1);
			g_strdelimit(sender,".",'_');
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen sender %s"),sender);
			gchar *request_path = g_strdup_printf(
					"/org/freedesktop/portal/desktop/request/%s/%s",
					sender,
					token);
			g_free(sender);
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen request_path %s"),request_path);
			guint subscription_id = g_dbus_connection_signal_subscribe(
					conn,
					"org.freedesktop.portal.Desktop",
					"org.freedesktop.portal.Request",
					"Response",
					request_path,
					NULL,
					G_DBUS_SIGNAL_FLAGS_NONE,
					on_response,
					this,
					NULL);

			GVariantBuilder options;
			g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
			g_variant_builder_add(&options,
					"{sv}",
					"handle_token",
					g_variant_new_string(token));
			GVariant *var = g_variant_builder_end(&options);
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen"));
			GVariant *reply = g_dbus_connection_call_sync(
					conn,
					"org.freedesktop.portal.Desktop",
					"/org/freedesktop/portal/desktop",
					"org.freedesktop.portal.Screenshot",
					"Screenshot",
					g_variant_new("(s@a{sv})", "", var),
					G_VARIANT_TYPE("(o)"),
					G_DBUS_CALL_FLAGS_NONE,
					-1,
					NULL,
					&err);
			if(!reply)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnCaptureScreen %s"),err->message);
			}
			const gchar *returned_path = NULL;
			g_variant_get(reply,"(&o)",&returned_path);
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen returned_path %s"),returned_path);
			GMainLoop *loop = g_main_loop_new(NULL,FALSE);
			g_object_set_data(G_OBJECT(conn), "loop", loop);
			g_main_loop_run(loop);
			OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCaptureScreen finish"));
			g_dbus_connection_signal_unsubscribe(conn,subscription_id);
			g_main_loop_unref(loop);
#else
#endif
		}
	}
}

void OPolyglot::ScanLanguageFrom()
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::ScanLanguageFrom"));
	this->LanguageFrom->Clear();
	wxArrayString languages = OPolyglotGetTranslatedLanguages(OPolyglotGetInstalledLanguagesFrom());
	languages.Sort(CompareLocaleNoCase);
	this->LanguageFrom->Append(languages);
	if(0 < this->LanguageFrom->GetCount())
	{
		wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
		if(!LanguageFrom->SetStringSelection(OPolyglotGetTranslateLanguage(config.Read(OPOLYGLOT_CONFIG_STRING_LANGUAGE_FROM,OPOLYGLOT_CONFIG_STRING_LANGUAGE_DEFAULT))))
		{
			LanguageFrom->SetSelection(0);
		}
		config.Write(OPOLYGLOT_CONFIG_STRING_LANGUAGE_FROM,OPolyglotGetOriginalLanguage(this->LanguageFrom->GetStringSelection()));
		buttonShowTranslator->Enable(true);
		buttonCaptureScreen->Enable(true);
	} else
	{
		buttonShowTranslator->Enable(false);
		buttonCaptureScreen->Enable(false);
	}
	OPOLYGLOT_DEBUG(wxT("LanguageFrom %s %d"),this->LanguageFrom->GetStringSelection(),this->LanguageFrom->GetSelection());
}

void OPolyglot::ScanLanguageTo()
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::ScanLanguageTo"));
	this->LanguageTo->Clear();
	wxArrayString languages = OPolyglotGetTranslatedLanguages(
			OPolyglotGetInstalledLanguagesTo(
				OPolyglotGetOriginalLanguage(LanguageFrom->GetStringSelection())));
	languages.Sort(CompareLocaleNoCase);
	this->LanguageTo->Append(languages);
	if(0 < this->LanguageTo->GetCount())
	{
		wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
		if(!LanguageTo->SetStringSelection(OPolyglotGetTranslateLanguage(config.Read(OPOLYGLOT_CONFIG_STRING_LANGUAGE_TO,OPOLYGLOT_CONFIG_STRING_LANGUAGE_DEFAULT))))
		{
			LanguageTo->SetSelection(0);
		}
		config.Write(OPOLYGLOT_CONFIG_STRING_LANGUAGE_TO,OPolyglotGetOriginalLanguage(this->LanguageTo->GetStringSelection()));
		buttonShowTranslator->Enable(true);
		buttonCaptureScreen->Enable(true);
	} else
	{
		buttonShowTranslator->Enable(false);
		buttonCaptureScreen->Enable(false);
	}

}

void OPolyglot::OnSelectLanguageFrom( wxCommandEvent& event )
{
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	OPOLYGLOT_MESSAGE(wxT("OnSelectLanguageFrom"));
	config.Write(OPOLYGLOT_CONFIG_STRING_LANGUAGE_FROM,OPolyglotGetOriginalLanguage(this->LanguageFrom->GetStringSelection()));
	this->ScanLanguageTo();
}


void OPolyglot::OnSelectLanguageTo( wxCommandEvent& event )
{
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	OPOLYGLOT_MESSAGE(wxT("OnSelectLanguageTo"));
	config.Write(OPOLYGLOT_CONFIG_STRING_LANGUAGE_TO,OPolyglotGetOriginalLanguage(this->LanguageTo->GetStringSelection()));
}

wxThread::ExitCode OPolyglot::Entry()
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry"));
	switch(typeThreadOPolyglot)
	{
		case OPOLYGLOT_THREAD_TYPE_SCREENSHOT:
			{
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry start translate screenshot"));
				this->Bind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadTranslator,this);
				wxStringInputStream sis(valueXML);
				wxXmlDocument 		inputDoc(sis);
				wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
				if(!inputDoc.GetRoot()->GetName().IsSameAs(wxT("ScreenshotFile")))
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry root node is not (ScreenshotFile) != %s"),inputDoc.GetRoot()->GetName());
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("Error root node (ScreenshotFile) != "),inputDoc.GetRoot()->GetName()));
					return (wxThread::ExitCode)0;
				}
				wxString fileName = inputDoc.GetRoot()->GetAttribute(wxS("fileName"));
				OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry screenshot file %s"),fileName);
				PIX *pixs = pixRead(fileName);
				if(!pixs)
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry error opened file %s"),fileName);
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("Error opened file "),fileName));
					return (wxThread::ExitCode)0;
				}
				PIX* pix_gray = pixConvertRGBToLuminance(pixs);
				pixDestroy(&pixs);
				pixs = pix_gray;
				if(!pixs)
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry error convert to gray %s"),fileName);
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("Failed to convert image to grayscale"),fileName));
					return (wxThread::ExitCode)0;
				}
				wxXmlDocument *xmlTranslate = new wxXmlDocument();
				if(!xmlTranslate->Load(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_WARNING(wxT("OPolyglot::Entry not load %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					wxXmlNode *root = new wxXmlNode(NULL,wxXML_ELEMENT_NODE,wxT("Texts"));
					xmlTranslate->SetRoot(root);
				}
				wxString codeLanguageFrom = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageFrom->GetStringSelection()));
				wxString codeLanguageTo = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageTo->GetStringSelection()));
				for(wxXmlNode *child = inputDoc.GetRoot()->GetChildren();child;child = child->GetNext())
				{
					int x,y,w,h;
					if(child->GetName().IsSameAs(wxT("TextRegion")))
					{
						if(child->GetAttribute(wxS("x")).ToInt(&x)
								&&child->GetAttribute(wxS("y")).ToInt(&y)
								&&child->GetAttribute(wxS("w")).ToInt(&w)
								&&child->GetAttribute(wxS("h")).ToInt(&h))
						{
							OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry start ocr %d %d %dx%d"),x,y,w,h);
							BOX *box = boxCreate(x,y,w,h);
							PIX *pixd = pixClipRectangle(pixs,box,NULL);
							boxDestroy(&box);
							if(!pixd)
							{
								OPOLYGLOT_ERROR(wxT("OPolyglot::Entry error pixClipRectangle(%d,%d,%dx%d)"),x,y,w,h);
								OPolyglotDialogError msg(this,wxString::Format(wxT("%s"),_("Failed pixClipRectangle")));
								return (wxThread::ExitCode)0;
							}
							l_int32 tresh,fg_val,bg_val;
							if(pixSplitDistributionFgBg(pixd,0.1f,1,&tresh,&fg_val,&bg_val,NULL) == 0)
							{
								OPOLYGLOT_ERROR(wxT("OPolyglot::Entry translate clipboard pixSplitDistributionFgBg"));
							}
							if(!child->GetAttribute(wxS("InvertColor")).IsEmpty())
							{
								pixInvert(pixd,pixd);
							}
							int whsize = static_cast<int>(config.ReadLong(OPOLYGLOT_CONFIG_INT_SAUVOLA_MINDIFF,OPOLYGLOT_CONFIG_INT_SAUVOLA_MINDIFF_DEFAULT));
							if(pixGetHeight(pixd) < (2*whsize+3))
							{
								OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry calculate new whsize"));
								whsize = (pixGetHeight(pixd)+3)/2;
							}

							PIX *pixBin =  pixSauvolaOnContrastNorm(pixd,whsize,NULL,NULL);
							if(!pixBin)
							{
								OPOLYGLOT_ERROR(wxT("OPolyglot::Entry error binarization image %dx%d start pixThresholdToBinary"),w,h);
								pixBin = pixThresholdToBinary(pixd, 128);
							}
							pixDestroy(&pixd);
							wxXmlNode *textNode = LibOPolyglotOCRAndTranslate(pixBin,codeLanguageFrom,codeLanguageTo,!child->GetAttribute(wxS("onlyOCR")).IsEmpty());
							pixDestroy(&pixBin);
							if(textNode == NULL)
							{
								OPOLYGLOT_ERROR(wxT("OPolyglot::Entry Failed ocr and translation"));
								//OPolyglotDialogError msg(this,wxString::Format(wxT("%s"),_("Failed ocr and translation")));
								wxThreadEvent *event = new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH);
								event->SetString(_("Failed ocr and translation"));
								wxQueueEvent(this,event);
								return (wxThread::ExitCode)0;
							}
							xmlTranslate->GetRoot()->AddChild(textNode);
						}
					}
				}
				if(!xmlTranslate->Save(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry failed to save changes  %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("Failed to save changed"),OPOLYGLOT_GET_XML_FILE_TRANSLATE));
				}
				delete xmlTranslate;
				pixDestroy(&pixs);
				OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry FINISH"));
				wxQueueEvent(this,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH));
			}
			break;
		case OPOLYGLOT_THREAD_TYPE_CLIPBOARD: 
			{
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry start translate clipboard"));
				wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
				this->Bind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadClipboardTranslator,this);
				wxXmlNode *nodeResult = new wxXmlNode(NULL,wxXML_ELEMENT_NODE,wxT("Text"));
				wxString codeLanguageFrom = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageFrom->GetStringSelection()));
				wxString codeLanguageTo = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageTo->GetStringSelection()));
				wxString dataToTranslate = oldValueClipboard;
				if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_ENABLED_PREPROCESSING,OPOLYGLOT_CONFIG_BOOL_ENABLED_PREPROCESSING_DEFAULT))
				{
					dataToTranslate = OPolyglotPreProcessingText(dataToTranslate);
				}
				nodeResult->AddAttribute(wxS("id"),GenerateUUIDv4());

				nodeResult->AddAttribute(wxS("original"),dataToTranslate);
				wxArrayString configs = OPolyglotCreateConfigsFromBergamot(codeLanguageFrom,codeLanguageTo);
				wxString filesYml = configs.Item(0)+wxS("\n");
				if(2 == configs.GetCount())
				{
					filesYml += configs.Item(1);
				}
				wxString res = LibOPolyglotTranslator(dataToTranslate,configs);
				if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_ENABLED_POSTPROCESSING,OPOLYGLOT_CONFIG_BOOL_ENABLED_POSTPROCESSING_DEFAULT))
				{
					res = OPolyglotPostProcessingText(res);
				}
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry data translated\n%s\n--------\n%s"),oldValueClipboard,res);
				nodeResult->AddAttribute(wxS("text"),res);
				nodeResult->AddAttribute(wxS("filesBergamot"),filesYml);
				wxXmlDocument *xmlTranslate = new wxXmlDocument();
				if(!xmlTranslate->Load(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_WARNING(wxT("OPolyglot::Entry not load %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					wxXmlNode *root = new wxXmlNode(NULL,wxXML_ELEMENT_NODE,wxT("Texts"));
					xmlTranslate->SetRoot(root);
				}
				xmlTranslate->GetRoot()->AddChild(nodeResult);
				if(!xmlTranslate->Save(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry failed to save changes  %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %s"),_("Failed to save changed"),OPOLYGLOT_GET_XML_FILE_TRANSLATE));
				}
				delete xmlTranslate;
				wxThreadEvent *event = new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH);
				event->SetString(res);
				wxQueueEvent(this,event);
			}
			break;
		case OPOLYGLOT_THREAD_TYPE_SIMPLE:
			{
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry start translate simple"));
				this->Bind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadSimpleTranslator,this);
				wxString codeLanguageFrom = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageFrom->GetStringSelection()));
				wxString codeLanguageTo = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageTo->GetStringSelection()));
				wxArrayString configs = OPolyglotCreateConfigsFromBergamot(codeLanguageFrom,codeLanguageTo);
				wxString res = LibOPolyglotTranslator(dataForTranslate,configs);
				wxThreadEvent *event = new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH);
				event->SetString(res);
				wxQueueEvent(this,event);
			}
			break;
		case OPOLYGLOT_THREAD_TYPE_PDF:
			{
				OPOLYGLOT_MESSAGE(wxT("OPolyglot::Entry start translate pdf"));
				this->Bind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadPDFTRanslator,this);
				int x1,x2,y1,y2;
				if(pdfStartBox.x < pdfEndBox.x)
				{
					x1 =pdfStartBox.x;
					x2 =pdfEndBox.x;
				} else
				{
					x1 = pdfEndBox.x;
					x2 = pdfStartBox.x;
				}
				if(pdfStartBox.y < pdfEndBox.y)
				{
					y1 = pdfStartBox.y;
					y2 = pdfEndBox.y;
				} else
				{
					y1 = pdfEndBox.y;
					y2 = pdfStartBox.y;
				}
				size_t numberPage = 0;
				while(numberPage < pdfDraw.GetCount())
				{
					if((pdfDraw.Item(numberPage).GetPosition().x < x1)&&
							(x1 < (pdfDraw.Item(numberPage).GetPosition().x+pdfDraw.Item(numberPage).GetSize().GetWidth()))&&
							(pdfDraw.Item(numberPage).GetPosition().y<y1)&&
							(y1 < (pdfDraw.Item(numberPage).GetPosition().y+pdfDraw.Item(numberPage).GetSize().GetHeight())))
					{
						break;
					}
					numberPage++;
				}
				if(numberPage == pdfDraw.GetCount())
				{

					wxQueueEvent(this,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH));
					return (wxThread::ExitCode)0;
				}
				OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry pdf find draw page %zu %d %d,%d %d,%d %d"),
						numberPage,x1,y1,pdfDraw.Item(numberPage).GetPosition().x,pdfDraw.Item(numberPage).GetPosition().y,
						pdfDraw.Item(numberPage).GetSourcePosition().x,pdfDraw.Item(numberPage).GetSourcePosition().y);
				x1 = x1 - pdfDraw.Item(numberPage).GetPosition().x + pdfDraw.Item(numberPage).GetSourcePosition().x;
				x2 = x2 - pdfDraw.Item(numberPage).GetPosition().x + pdfDraw.Item(numberPage).GetSourcePosition().x;
				y1 = y1 - pdfDraw.Item(numberPage).GetPosition().y + pdfDraw.Item(numberPage).GetSourcePosition().y;
				y2 = y2 - pdfDraw.Item(numberPage).GetPosition().y + pdfDraw.Item(numberPage).GetSourcePosition().y;

				pdfStartBox = wxDefaultPosition;
				pdfEndBox = wxDefaultPosition;
				wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
				wxXmlDocument *xmlTranslate = new wxXmlDocument();
				if(!xmlTranslate->Load(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_WARNING(wxT("OPolyglot::Entry not load %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					wxXmlNode *root = new wxXmlNode(NULL,wxXML_ELEMENT_NODE,wxT("Texts"));
					xmlTranslate->SetRoot(root);
				}

				FPDF_PAGE page = FPDF_LoadPage(static_cast<FPDF_DOCUMENT>(pdfDoc),currentPagePDF->GetValue()-1+static_cast<int>(numberPage));
				if(!page)
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry Failed to load page %d"),currentPagePDF->GetValue()-1+static_cast<int>(numberPage));
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %d"),_("Failed to load page"),currentPagePDF->GetValue()-1+static_cast<int>(numberPage)));
					this->Destroy();
					return (wxThread::ExitCode)0;
				}
				FPDF_BITMAP bitmap300 = FPDFBitmap_CreateEx(
						FPDF_GetPageWidth(page)*300/72,
						FPDF_GetPageHeight(page)*300/72,
						FPDFBitmap_Gray,NULL,0);
				FPDFBitmap_FillRect(bitmap300,0,0,
						FPDF_GetPageWidth(page)*300/72,
						FPDF_GetPageHeight(page)*300/72,
						0xffffffff);
				int pageStartX = x1*300*OPolyglotGetZoomDivFactor(DocumentZoomPDF->GetStringSelection())/
					(documentViewPDF->GetDPI().GetWidth()*OPolyglotGetZoomMulFactor(DocumentZoomPDF->GetStringSelection()));
				int pageWidth = x2*300*OPolyglotGetZoomDivFactor(DocumentZoomPDF->GetStringSelection())/
					((documentViewPDF->GetDPI().GetWidth() )*OPolyglotGetZoomMulFactor(DocumentZoomPDF->GetStringSelection())) - pageStartX;
				int pageStartY = y1*300*OPolyglotGetZoomDivFactor(DocumentZoomPDF->GetStringSelection())/
					(documentViewPDF->GetDPI().GetHeight()*OPolyglotGetZoomMulFactor(DocumentZoomPDF->GetStringSelection()));
				int pageHeight = y2*300*OPolyglotGetZoomDivFactor(DocumentZoomPDF->GetStringSelection())/
					((documentViewPDF->GetDPI().GetHeight() )*OPolyglotGetZoomMulFactor(DocumentZoomPDF->GetStringSelection())) - pageStartY;
				FPDF_RenderPageBitmap(bitmap300,page,0,0,FPDF_GetPageWidth(page)*300/72,FPDF_GetPageHeight(page)*300/72,0,FPDF_GRAYSCALE|FPDF_PRINTING);
				uint8_t *data300 = static_cast<uint8_t *>(FPDFBitmap_GetBuffer(bitmap300));
				OPOLYGLOT_DEBUG(wxT("OPolyglotDocument::Entry pixCreate(%dx%d)"),pageWidth,pageHeight);
				PIX *pix = pixCreate(pageWidth,pageHeight,8);
				PIX *pixFinish=NULL;
				for(int iy = 0; iy < pageHeight;iy++)
				{
					int idy300 = (iy+pageStartY)*FPDFBitmap_GetStride(bitmap300);
					l_uint32* dst_row = (l_uint32 *)pixGetData(pix) + iy*pixGetWpl(pix);
					for(int ix = 0; ix < pageWidth;ix++)
					{
						SET_DATA_BYTE(dst_row,ix,data300[idy300+ix+pageStartX]);
					}
				}
				FPDFBitmap_Destroy(bitmap300);
				FPDF_ClosePage(page);
				l_int32 tresh,fg_val,bg_val;
				if(InvertColorOCRPDF->GetValue())
				{
					pixInvert(pix,pix);
				}
				if(pixSplitDistributionFgBg(pix,0.1f,1,&tresh,&fg_val,&bg_val,NULL) ==0 )
				{
				}
				OPOLYGLOT_DEBUG(wxT("pixSplitDistributionFgBg tresh %d,fg_val %d,bg_val %d"),tresh,fg_val,bg_val);
				int whsize = static_cast<int>(config.ReadLong(OPOLYGLOT_CONFIG_INT_SAUVOLA_MINDIFF,OPOLYGLOT_CONFIG_INT_SAUVOLA_MINDIFF_DEFAULT));
				if(pixGetHeight(pix) < (2*whsize+3))
				{
					OPOLYGLOT_DEBUG(wxT("OPolyglot::Entry calculate new whsize pdf"));
					whsize = (pixGetHeight(pix)+2)/2;
				}
				pixFinish = pixSauvolaOnContrastNorm(pix,whsize,NULL,NULL);
				if(!pixFinish)
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry error binarization image start pixThresholdToBinary"));
					pixFinish = pixThresholdToBinary(pix, tresh);
				}
				pixDestroy(&pix);
				wxString codeLanguageFrom = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(this->LanguageFrom->GetStringSelection()));
				wxString codeLanguageTo = OPolyglotGetCodeFromLanguage(OPolyglotGetOriginalLanguage(LanguageTo->GetStringSelection()));
				wxXmlNode *textNode = LibOPolyglotOCRAndTranslate(pixFinish,codeLanguageFrom,codeLanguageTo,OnlyOCRPDF->GetValue());
				pixDestroy(&pixFinish);
				xmlTranslate->GetRoot()->AddChild(textNode);

				if(!xmlTranslate->Save(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
				{
					OPOLYGLOT_ERROR(wxT("OPolyglot::Entry Failed to save changes %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
					OPolyglotDialogError msg(this,wxString::Format(wxT("%s %d"),_("Failed to save changes"),currentPagePDF->GetValue()-1));
				}
				delete xmlTranslate;
				wxQueueEvent(this,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH));
			}
			break;
		default:
			OPOLYGLOT_ERROR(wxT("OPolyglot::Entry unknown thread type:%d"),typeThreadOPolyglot);
			break;
	}
	return (wxThread::ExitCode)0;
}

void OPolyglot::OnFinishThreadTranslator(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnFinishThreadTranslator"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadTranslator,this);
	this->Enable(true);
	//viewTextTranslate->ViewTranslate();	
	progress->Finish();
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}
	if(!event.GetString().IsEmpty())
	{
		wxMessageDialog msg(this,event.GetString(),wxT("OPolyglot"),wxICON_ERROR|wxOK);
		msg.ShowModal();
		return;
	}
	ViewTranslate();
}

void OPolyglot::OnFinishThreadClipboardTranslator(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnFinishThreadClipboardTranslator %s"),event.GetString());
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadClipboardTranslator,this);
	this->Enable(true);
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}
	progress->Finish();
	if(flagCopyClipboardOnlyPortal)
	{
#ifdef __WXGTK__
		portalClipboardValue = event.GetString();
		oldValueClipboard = portalClipboardValue;
		portalStartWriteClipboard();
#endif
	} else
	{
		if(wxTheClipboard->Open())
		{
			wxTheClipboard->SetData(new wxTextDataObject(event.GetString()));
			oldValueClipboard = event.GetString();
			wxTheClipboard->Close();
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnFinishThreadClipboardTranslator Failed wxTheClipboard->Open"));
			timerClipboardTranslation->Stop();
			checkClipboardTranslation->SetValue(false);
			checkClipboardTranslation->Enable(false);
			OPolyglotDialogError ode(this,wxS("Failed wxTheClipboard->Open"));
		}
	}
	if(!config.ReadBool(OPOLYGLOT_CONFIG_BOOL_HIDE_CLIPBOARD,OPOLYGLOT_CONFIG_BOOL_HIDE_CLIPBOARD_DEFAULT))
	{
		ViewTranslate();
	} else
	{
		LoadXML();
	}
	timerClipboardTranslation->Start(1500);
}

void OPolyglot::OnCloseDownloadLanguage(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCloseDownloadLanguage"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseDownloadLanguage,this);
	child = nullptr;
	ScanLanguageFrom();
	ScanLanguageTo();
	//SetShow(true);
	wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}

}

void OPolyglot::OnCloseSetup(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCloseSetup"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseSetup,this);
	child = nullptr;
	ScanLanguageFrom();
	ScanLanguageTo();
	//Show(true);
	if(!this->IsShown())
	{
		wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	}
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}
}


void OPolyglot::OnCloseAbout(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCloseAbout"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnCloseAbout,this);
	child = nullptr;
	//Show(true);
	if(!this->IsShown())
	{
		wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	}
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}
}

void OPolyglot::OnStartThreadTranslator(wxThreadEvent &event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnStartThreadTranslator"));
	child = nullptr;
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnStartThreadTranslator,this);
	if(event.GetString().IsEmpty())
	{
		OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnStartOCR CANCEL"));
		wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
		if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
		{
			this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
		} else
		{
			this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
		}
		return;
	}
	this->Enable(false);
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnStartOCR"));
	this->Raise();

	progress = new OPolyglotDialogProgress(this,_("Translating..."));
	progress->Show();
	valueXML = event.GetString();
	typeThreadOPolyglot = OPOLYGLOT_THREAD_TYPE_SCREENSHOT;
	if((IS_NULLPTR(GetThread()))||(!(GetThread()->IsRunning())))
	{
		if(CreateThread(wxTHREAD_JOINABLE) != wxTHREAD_NO_ERROR)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnStartOCR could not create the worker thread!"));
			OPolyglotDialogError msg(this,_("Could not create the worker thread!"));
			return;
		}
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnStartOCR thread created"));
		if(GetThread()->Run() != wxTHREAD_NO_ERROR)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnStartOCR could not run the worker thread!"));
			OPolyglotDialogError msg(this,_("Could not run the worker thread!"));
			return;
		}
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnStartOCR thread runing"));
	}  else
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::OnStartOCR thread is running"));
	}
}


void OPolyglot::OnClose( wxCloseEvent& event ) { 
	OPOLYGLOT_MESSAGE(wxT("OnClose"));
	if(wxTaskBarIcon::IsAvailable())
	{
		OPOLYGLOT_MESSAGE(wxT("hide to tray"));
		wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	} else
	{
		OPOLYGLOT_MESSAGE(wxT("close window"));
		wxQueueEvent(this->handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_EXIT));
	}
}

void OPolyglot::OnScreenshot(wxThreadEvent &event)
{
	wxString fileName = event.GetString();
#ifdef __WXGTK__ 
	wxURI uri(fileName);
	if(uri.HasScheme())
	{
		wxString decodedPath = wxURI::Unescape(uri.GetPath());
		wxFileName file(decodedPath);
		fileName = file.GetFullPath();
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnScreenshot %s is URI %s"),fileName,uri.GetPath());

	} else
	{
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnScreenshot %s is not URI"),fileName);
	}
#endif
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnScreenshot %s"),fileName);
	if(event.GetInt() != 0)
	{
		if(!wxFileName::FileExists(fileName))
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnScreenshot is file not exist %s"),fileName);
			OPolyglotDialogError msg(this,wxS("not create screenshot"));
			return;
		}

		this->Bind(wxEVT_COMMAND_OPOLYGLOT_CLOSE_CHILD,&OPolyglot::OnStartThreadTranslator,this);
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
		OPolyglotFullscreenFrame *fullscreen = new OPolyglotFullscreenFrame(this,fileName);
		fullscreen->Raise();
		child = static_cast<wxWindow *>(fullscreen);
	}
}

void OPolyglot::OnShowTranslator(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnShowTranslator %s"),OPOLYGLOT_BOOL_TO_STRING(buttonShowTranslator->GetValue()));
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(buttonShowTranslator->GetValue())
	{
		notebookTranslator->Show(true);
		buttonShowTranslator->SetLabel(_("Hide"));
	} else
	{
		notebookTranslator->Show(false);
		buttonShowTranslator->SetLabel(_("Show Translator"));
		this->Unbind(wxEVT_SIZE,wxSizeEventHandler(OPolyglot::OnSize),this);
	}
	if(static_cast<int>(config.ReadLong(OPOLYGLOT_CONFIG_INT_HEIGHT,OPOLYGLOT_CONFIG_INT_HEIGHT_DEFAULT))== -1)
	{
		MainVBox->Fit(this);
	} else
	{
		if(notebookTranslator->IsShown())
		{
			this->SetSize(static_cast<int>(config.ReadLong(OPOLYGLOT_CONFIG_INT_WIDTH,OPOLYGLOT_CONFIG_INT_WIDTH_DEFAULT)),
						static_cast<int>(config.ReadLong(OPOLYGLOT_CONFIG_INT_HEIGHT,OPOLYGLOT_CONFIG_INT_HEIGHT_DEFAULT)));
		} else
		{
			MainVBox->Fit(this);
		}
	}
	MainVBox->Layout();
	if(buttonShowTranslator->GetValue())
	{
		this->Bind(wxEVT_SIZE,wxSizeEventHandler(OPolyglot::OnSize),this);
	} 
}

void OPolyglot::OnTextSource(wxCommandEvent& event)
{
	timerStartSimpleTranslation->Start(1500,wxTIMER_ONE_SHOT);
	LanguageFrom->Enable(false);
	LanguageTo->Enable(false);
	buttonCopySimple->Enable(false);
}

void OPolyglot::OnTimeStartSimpleTranslation(wxTimerEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnTimeStartSimpleTranslation"));
	if((IS_NULLPTR(GetThread()))||(!(GetThread()->IsRunning())))
	{
		textTranslate->Enable(false);
		textTranslate->SetValue(_("translation process..."));
		typeThreadOPolyglot = OPOLYGLOT_THREAD_TYPE_SIMPLE;
		dataForTranslate = textOriginal->GetValue();
		timerClipboardTranslation->Stop();
		if(dataForTranslate.IsEmpty())
		{
			return;
		}
		if(CreateThread(wxTHREAD_JOINABLE) != wxTHREAD_NO_ERROR)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeStartSimpleTranslation could not create the worker thread!"));
			OPolyglotDialogError msg(this,_("Could not create the worker thread!"));
			return;
		}
		if(GetThread()->Run() != wxTHREAD_NO_ERROR)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnTimeStartSimpleTranslation could not run the worker thread!"));
			OPolyglotDialogError msg(this,_("Could not run the worker thread!"));
			return;
		}
	} else
	{
		timerStartSimpleTranslation->Start(100,wxTIMER_ONE_SHOT);
	}
}

void OPolyglot::OnFinishThreadSimpleTranslator(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnFinishThreadSimpleTranslator"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadSimpleTranslator,this);
	LanguageFrom->Enable(true);
	LanguageTo->Enable(true);
	if(!event.GetString().IsEmpty())
	{
		buttonCopySimple->Enable(true);
		textTranslate->Enable(true);
		textTranslate->SetValue(event.GetString());
	}
	if(checkClipboardTranslation->GetValue())
	{
		timerClipboardTranslation->Start(1500);
	}
}

void OPolyglot::OnDoubleClickViewTranslate(wxStyledTextEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnDoubleClickViewTranslate"));
	wxString findId = wxEmptyString;
	for(size_t i = 0; (i < ids.GetCount())&&findId.IsEmpty();++i)
	{
		if((ids.Item(i).GetStart() <= event.GetLine())&&(event.GetLine() < ids.Item(i).GetEnd()))
		{
			findId = ids.Item(i).GetId();
		}
	}
	if(findId.IsEmpty())
	{
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnDoubleClickViewTranslate from line %d not find ID"),event.GetLine());
	} else
	{
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnDoubleClickViewTranslate %d %s"),event.GetLine(),findId);
		OPolyglotEditTranslating *edit=new OPolyglotEditTranslating(this,OPOLYGLOT_GET_XML_FILE_TRANSLATE,findId,event.GetLine()+1);
		edit->Show(true);
		//this->Show(false);
		wxQueueEvent(handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	}
}


void OPolyglot::LoadXML(int oldLineCount )
{
	int countLines = 0;
	buttonCopyTranslation->Enable(false);
	buttonClearTranslation->Enable(false);
	textViewTranslate->SetReadOnly(false);
	textViewTranslate->AnnotationClearAll();
	textViewTranslate->AnnotationSetVisible(wxSTC_ANNOTATION_STANDARD);
	if(oldLineCount == -1)
	{
		oldLineCount = textViewTranslate->GetLineCount();
		for(int i =0; i < textViewTranslate->GetLineCount();i++)
		{
			countLines += textViewTranslate->WrapCount(i);
		}
	} else
	{

		for(int  i = 0; i < oldLineCount-1;i++)
		{
			countLines += textViewTranslate->WrapCount(i);
		}
	}
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::LoadXML(%d) ids %zu"),oldLineCount,ids.GetCount());
	textViewTranslate->Clear();
	textViewTranslate->ClearAll();
	wxXmlDocument doc;
	if(!doc.Load(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::LoadXML not load %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
		return;
	}
	if(!doc.GetRoot()->GetName().IsSameAs(wxT("Texts")))
	{
		OPOLYGLOT_ERROR(wxT("OPolyglot::LoadXML not valid root %s not \"Texts\n"),doc.GetRoot()->GetName());
		return;
	}
	ids.Clear();
	int s = textViewTranslate->GetLineCount();
	for(wxXmlNode *child = doc.GetRoot()->GetChildren();child;child = child->GetNext())
	{
		if(child->GetName().IsSameAs(wxT("Text")))
		{
			int start= textViewTranslate->GetTextLength();
			int startLine = textViewTranslate->GetLineCount() -s;
			wxString value = wxEmptyString;
			if(child->GetAttribute(wxS("onlyOCR")).IsEmpty())
			{
				value = child->GetAttribute(wxT("text"));
				if(value.GetChar(value.Length()-1) != '\n')
				{
					value = wxString::Format(wxT("%s\n"),value);
				}
			} else
			{
				value = child->GetAttribute(wxT("original"));
				if(value.GetChar(value.Length()) != '\n')
				{
					value = wxString::Format(wxT("%s\n"),value);
				}
			}
			textViewTranslate->AppendText(value);
			int end = textViewTranslate->GetTextLength();
			textViewTranslate->StartStyling(start);
			textViewTranslate->SetStyling(end-start,wxSTC_STYLE_DEFAULT);
			int endLine = textViewTranslate->GetLineCount() - s;
			if(!child->GetAttribute(wxS("id")).IsEmpty())
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::LoadXML %s(%d,%d)"),child->GetAttribute(wxS("id")),startLine,endLine);
				wxString id = child->GetAttribute(wxS("id"));
				ids.Add(OPolyglotIdLine(id,startLine,endLine));
			} else
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::LoadXML WARNING not find id"));
			}
		}
	}
	if((countLines != 0)&&(oldLineCount < textViewTranslate->GetLineCount())&&(0 <= (oldLineCount-2)))
	{
		textViewTranslate->AnnotationSetText(oldLineCount-2,wxS("----------------------------------------------------"));
		textViewTranslate->AnnotationSetStyle(oldLineCount-2,wxSTC_STYLE_DEFAULT);
		OPOLYGLOT_DEBUG(wxT("OPolyglot::LoadXML oldLineCount-2 %d"),oldLineCount);

	} else
	{
		countLines = 0;
	}
	if(!textViewTranslate->GetValue().IsEmpty())
	{
		buttonCopyTranslation->Enable(true);
		buttonClearTranslation->Enable(true);
	}
	textViewTranslate->Update();
	textViewTranslate->SetFirstVisibleLine(countLines);
	textViewTranslate->SetReadOnly(true);
	textViewTranslate->Update();
}

void OPolyglot::ViewTranslate()
{
	LoadXML();
	if(!this->IsShown())
	{
		wxQueueEvent(handler,new wxThreadEvent(wxEVT_COMMAND_OPOLYGLOT_CHANGE_SHOW));
	}
	notebookTranslator->SetSelection(1);
	if(!buttonShowTranslator->GetValue())
	{
		buttonShowTranslator->SetValue(true);
		wxQueueEvent(this->buttonShowTranslator,new wxCommandEvent(wxEVT_TOGGLEBUTTON,buttonShowTranslator->GetId()));
	}
}

void OPolyglot::OnFinishEditingTranslate(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnFinishEditingTranslate"));
	this->Show(true);
	LoadXML(event.GetInt());
}

void OPolyglot::OnOpenPDF(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnOpenPDF"));
	wxFileDialog
		openFileDialog(this, _("Open pdf file"), wxGetHomeDir(), "",
				"*.pdf", wxFD_OPEN|wxFD_FILE_MUST_EXIST);

	if (openFileDialog.ShowModal() == wxID_CANCEL)
	{
		OPOLYGLOT_WARNING(wxT("OPolyglot::OnOpenPDF cancelled by user"));
		return;     
	}
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnOpenPDF(%s)"),openFileDialog.GetPath());
	wxString passwd =wxEmptyString;
_open_pdf:
	FPDF_DOCUMENT doc = FPDF_LoadDocument(openFileDialog.GetPath(),passwd.utf8_str().data());
	if(!doc)
	{
		if(4 == FPDF_GetLastError())
		{
			wxString msg = wxString::Format(wxT("%s%s"),
					_("enter password for..."),
					openFileDialog.GetPath());
			if(!passwd.IsEmpty())
			{
				wxMessageDialog md(this,_("wrong password"),wxT("OPolyglot"),wxOK|wxICON_ERROR);
				md.ShowModal();
			}
			wxPasswordEntryDialog ped(this,
					msg,
					wxT("OPolyglot"));
			if(ped.ShowModal() == wxID_OK)
			{
				passwd = ped.GetValue();//.utf8_str().data();
				goto _open_pdf;
			}

		}
		OPOLYGLOT_ERROR(wxT("OPolyglot::OnOpenPDF error load %s:%ld"),openFileDialog.GetPath(),FPDF_GetLastError());
		pdfDoc = nullptr;
		return;
	}
	pdfDoc = static_cast<void *>(doc);
	allCountPagePDF->SetLabel(wxString::Format(wxT("%d"),FPDF_GetPageCount(static_cast<FPDF_DOCUMENT>(pdfDoc))));
	currentPagePDF->SetRange(1,FPDF_GetPageCount(static_cast<FPDF_DOCUMENT>(pdfDoc)));
	currentPagePDF->SetValue(1);
	pdfStartBox = wxDefaultPosition;
	documentViewPDF->Bind( wxEVT_LEFT_DOWN,  &OPolyglot::OnLeftDownPDF , this );
	documentViewPDF->Bind( wxEVT_LEFT_UP,  &OPolyglot::OnStartTranslatePDF, this );
	documentViewPDF->Bind( wxEVT_MOTION, &OPolyglot::OnMotionPDF , this );
	documentViewPDF->Bind( wxEVT_MOUSEWHEEL,  &OPolyglot::OnMouseWheelPDF , this );
	int size = PdfLoadPages();
	//CachedPdf(0);

	vScrollPDF->SetScrollbar(0,documentViewPDF->GetSize().GetHeight(),size,documentViewPDF->GetSize().GetHeight());
	vBoxPDF2->Layout();
	hBoxPDF->Layout();
	this->Layout();
	//documentViewPDF->SendSizeEvent();
	currentPagePDF->Show(true);
	staticTextOf->Show(true);
	allCountPagePDF->Show(true);
	DocumentZoomPDF->Show(true);
	InvertColorOCRPDF->Show(true);
	OnlyOCRPDF->Show(true);
	PdfToolBar->Layout();
	documentViewPDF->Refresh();
}


void OPolyglot::OnPaintPDF(wxPaintEvent& event)
{
	wxMutexLocker lock(mutexPaintPDF);
	wxAutoBufferedPaintDC dc(documentViewPDF);
	dc.SetBackground(wxColour(128,128,128));
	dc.Clear();
	if(IS_NULLPTR(pdfDoc))
	{
		return;
	}
	pdfDraw.Clear();
	OPOLYGLOT_DEBUG(wxT("OPolyglot::OnPaintPDF"));
#if 1
	int startPosition = vScrollPDF->GetThumbPosition();
	int startYDraw = 0;
	size_t i =0;
	while((i < pdf.GetCount()))
	{
		if((startPosition < pdf.Item(i).GetSize().GetHeight())&&(startYDraw < documentViewPDF->GetSize().GetHeight()))
		{
			if(flagCalculateCurrentPage)
			{
				if(currentPagePDF->GetValue() != static_cast<int>((i+1)))
				{
					CachedPdf(i);
				}
				currentPagePDF->SetValue(i+1);
				flagCalculateCurrentPage= false;
			}
			if(!pdf.Item(i).IsCached())
			{
				CachedPdf(i);
			}
			int height = pdf.Item(i).GetSize().GetHeight()-startPosition;
			if((documentViewPDF->GetSize().GetHeight()-startYDraw) < height)
			{
				height = documentViewPDF->GetSize().GetHeight()-startYDraw;
			}
			int x = 0;
			if(pdf.Item(i).GetSize().GetWidth() <= documentViewPDF->GetSize().GetWidth())
			{
				x = (documentViewPDF->GetSize().GetWidth() - pdf.Item(i).GetSize().GetWidth())/2;
			} else
			{
				x = hScrollPDF->GetThumbPosition();
			}
			int width = documentViewPDF->GetSize().GetWidth();
			int startX = 0;
			if(pdf.Item(i).GetSize().GetWidth() < width)
			{
				width = pdf.Item(i).GetSize().GetWidth();
			} else
			{
				startX = hScrollPDF->GetThumbPosition();
			}
			if(pdf.Item(i).GetMemoryDC()->IsOk())
			{
				dc.Blit(x,startYDraw,width,height,pdf.Item(i).GetMemoryDC(),startX,startPosition,wxCOPY,false,-1,-1);
				pdfDraw.Add(OPolyglotPdfPageDraw(x,startYDraw,width,height,startX,startPosition));
				OPOLYGLOT_DEBUG(wxT("OPolyglot::OnPaintPDF %zu %d %d"),i,startX,startPosition);
			} else
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnPaintPDF failed memDC %zu"),i);
			}
			startPosition = 0;
			startYDraw += height;
			startYDraw += 5;


		} else
		{
			if(0 <= startPosition)
			{
				startPosition -= pdf.Item(i).GetSize().GetHeight();
				startPosition -= 5;
			}

		}
		i++;
	}
	i = 0;
	wxPoint screenPos = documentViewPDF->ScreenToClient(wxGetMousePosition());
	if(pdfStartBox.x != -1)
	{
		OPOLYGLOT_DEBUG(wxT("OPolyglot::OnPaintPDF start find"));
		while(i < pdfDraw.GetCount())
		{
			if((pdfDraw.Item(i).GetPosition().x < pdfStartBox.x)&&
					(pdfStartBox.x < (pdfDraw.Item(i).GetPosition().x+pdfDraw.Item(i).GetSize().GetWidth()))&&
					(pdfDraw.Item(i).GetPosition().y < pdfStartBox.y)&&
					(pdfStartBox.y < (pdfDraw.Item(i).GetPosition().y+pdfDraw.Item(i).GetSize().GetHeight())))
			{
				wxColour col;
				//dc.GetPixel(startBoxX,startBoxY,&col);
				//col.Set(~col.GetRed(),~col.GetGreen(),~col.GetBlue());
				col.Set(118,184,42);
				wxPen pen(col,2,wxPENSTYLE_SHORT_DASH);
				dc.SetPen(pen);
				int x1,x2,y1,y2;
				if(screenPos.x < pdfStartBox.x)
				{
					x1 = screenPos.x;
					x2 = pdfStartBox.x;
				} else
				{
					x1 = pdfStartBox.x;
					x2 = screenPos.x;
				}
				if(screenPos.y < pdfStartBox.y)
				{
					y1 = screenPos.y;
					y2 = pdfStartBox.y;
				} else
				{
					y1 = pdfStartBox.y;
					y2 = screenPos.y;
				}
				if(x1 < pdfDraw.Item(i).GetPosition().x)
				{
					x1 = pdfDraw.Item(i).GetPosition().x;
				}
				if(y1 < pdfDraw.Item(i).GetPosition().y)
				{
					y1 = pdfDraw.Item(i).GetPosition().y;
				}
				if((pdfDraw.Item(i).GetPosition().x +pdfDraw.Item(i).GetSize().GetWidth())< x2)
				{
					x2 = pdfDraw.Item(i).GetPosition().x+pdfDraw.Item(i).GetSize().GetWidth();
				}
				if((pdfDraw.Item(i).GetPosition().y + pdfDraw.Item(i).GetSize().GetHeight()) < y2)
				{
					y2 = pdfDraw.Item(i).GetPosition().y+pdfDraw.Item(i).GetSize().GetHeight();
				}
				dc.DrawLine(x1,y1,x2,y1);
				dc.DrawLine(x2,y1,x2,y2);
				dc.DrawLine(x2,y2,x1,y2);
				dc.DrawLine(x1,y2,x1,y1);
			}
			i++;
		}
	}
#endif
#if 0
	int w,h;
	w = pageDocumentPDF.GetWidth();
	h = pageDocumentPDF.GetHeight();
	if(documentViewPDF->GetSize().GetWidth() < w)
	{
		w = documentViewPDF->GetSize().GetWidth();
		pdfStartPage = wxPoint(0,pdfStartPage.y);
		pdfEndPage = wxPoint(w,pdfEndPage.y);
	} else
	{
		pdfStartPage = wxPoint((documentViewPDF->GetSize().GetWidth()-w)/2,pdfStartPage.y);
		pdfEndPage = wxPoint(pdfStartPage.x + w,pdfEndPage.y);
	}
	if(documentViewPDF->GetSize().GetHeight() < h)
	{
		h = documentViewPDF->GetSize().GetHeight();
		pdfStartPage = wxPoint(pdfStartPage.x,0);
		pdfEndPage = wxPoint(pdfEndPage.x,h);
	} else
	{
		pdfStartPage = wxPoint(pdfStartPage.y,(documentViewPDF->GetSize().GetHeight()-h)/2);
		pdfEndPage = wxPoint(pdfEndPage.x,pdfStartPage.y+h);
	}
	wxMemoryDC memDC(pageDocumentPDF);
	dc.Blit(pdfStartPage.x,pdfStartPage.y,w,h,&memDC,hScrollPDF->GetThumbPosition(),vScrollPDF->GetThumbPosition(),wxCOPY,false,-1,-1);
	if(pdfStartBox.x != -1)
	{
		wxColour col;
		//dc.GetPixel(startBoxX,startBoxY,&col);
		//col.Set(~col.GetRed(),~col.GetGreen(),~col.GetBlue());
		col.Set(118,184,42);
		wxPen pen(col,2,wxPENSTYLE_SHORT_DASH);
		dc.SetPen(pen);
		wxPoint screenPos = documentViewPDF->ScreenToClient(wxGetMousePosition());
		int x1,x2,y1,y2;
		if(screenPos.x < pdfStartBox.x)
		{
			x1 = screenPos.x;
			x2 = pdfStartBox.x;
		} else
		{
			x1 = pdfStartBox.x;
			x2 = screenPos.x;
		}
		if(screenPos.y < pdfStartBox.y)
		{
			y1 = screenPos.y;
			y2 = pdfStartBox.y;
		} else
		{
			y1 = pdfStartBox.y;
				y2 = screenPos.y;
			}
			if(pdfEndPage.x < x2)
			{
				x2 = pdfEndPage.x;
		}
		if(pdfEndPage.y < y2)
		{
			y2 = pdfEndPage.y;
		}
		dc.DrawLine(x1,y1,x2,y1);
		dc.DrawLine(x2,y1,x2,y2);
		dc.DrawLine(x2,y2,x1,y2);
		dc.DrawLine(x1,y2,x1,y1);
	}
#endif
}

void OPolyglot::OnVScrollPDF(wxScrollEvent& event)
{
	documentViewPDF->Refresh();
}

void OPolyglot::OnHScrollPDF(wxScrollEvent& event) 
{
	documentViewPDF->Refresh();
}

void OPolyglot::OnLeftDownPDF(wxMouseEvent& event)
{
	OPOLYGLOT_DEBUG(wxT("OPolyglot::OnLeftDownPDF %d %d"),event.GetX(),event.GetY());
	for(size_t i =0;i < pdfDraw.GetCount();i++)
	{
		if((pdfDraw.Item(i).GetPosition().x<= event.GetX())&&
				(event.GetX() <= (pdfDraw.Item(i).GetPosition().x+pdfDraw.Item(i).GetSize().GetWidth()))&&
				(pdfDraw.Item(i).GetPosition().y <= event.GetY())&&
				(event.GetY() <= (pdfDraw.Item(i).GetPosition().y+pdfDraw.Item(i).GetSize().GetHeight())))
		{
			this->SetCursor(wxCURSOR_SIZING );
			pdfStartBox = wxPoint(event.GetX(),event.GetY());
		}
	}
}

void OPolyglot::OnStartTranslatePDF(wxMouseEvent& event)
{
	pdfEndBox = wxPoint(event.GetX(),event.GetY());
	if(pdfStartBox.x == -1)
	{
		return;
	}
	if(pdfEndBox.x <= pdfStartBox.x)
	{
		if((pdfStartBox.x- pdfEndBox.x) < 50)
		{
			this->SetCursor(wxCURSOR_ARROW);
			pdfStartBox = wxDefaultPosition;
			documentViewPDF->Refresh();
			return;
		}
	} else
	{
		if((pdfEndBox.x -pdfStartBox.x) < 50)
		{
			this->SetCursor(wxCURSOR_ARROW);
			pdfStartBox = wxDefaultPosition;
			documentViewPDF->Refresh();
			return;
		}
	}
	if(pdfEndBox.y <= pdfStartBox.y)
	{
		if((pdfStartBox.y - pdfEndBox.y)<10)
		{
			this->SetCursor(wxCURSOR_ARROW);
			pdfStartBox = wxDefaultPosition;
			documentViewPDF->Refresh();
			return;
		}
	} else
	{
		if((pdfEndBox.y - pdfStartBox.y)<10)
		{
			this->SetCursor(wxCURSOR_ARROW);
			pdfStartBox = wxDefaultPosition;
			documentViewPDF->Refresh();
			return;
		}
	}
	documentViewPDF->Unbind( wxEVT_LEFT_DOWN,  &OPolyglot::OnLeftDownPDF , this );
	documentViewPDF->Unbind( wxEVT_LEFT_UP,  &OPolyglot::OnStartTranslatePDF , this );
	documentViewPDF->Unbind( wxEVT_MOTION, &OPolyglot::OnMotionPDF , this );
	documentViewPDF->Unbind( wxEVT_MOUSEWHEEL,  &OPolyglot::OnMouseWheelPDF , this );
	currentPagePDF->Enable(false);
	vScrollPDF->Enable(false);
	hScrollPDF->Enable(false);
	currentPagePDF->Enable(false);
	LanguageFrom->Enable(false);
	LanguageTo->Enable(false);
	buttonCaptureScreen->Enable(false);

	OPOLYGLOT_DEBUG(wxT("OPolyglotDocument::OnStartTranslate %d %d %d"),currentPagePDF->GetValue()-1,event.GetX(),event.GetY());
	this->SetCursor(wxCURSOR_ARROW);
	documentViewPDF->Refresh();
	typeThreadOPolyglot = OPOLYGLOT_THREAD_TYPE_PDF;
	progress = new OPolyglotDialogProgress(this,_("Translating..."));
	progress->Show();
	timerClipboardTranslation->Stop();
	if (CreateThread(wxTHREAD_JOINABLE) != wxTHREAD_NO_ERROR)
	{
		OPOLYGLOT_ERROR("OPolyglot::OnStartTranslatePDF Could not create the worker thread!");
		OPolyglotDialogError msg(this,_("Could not create the worker thread!"));
		return;
	}

	if (GetThread()->Run() != wxTHREAD_NO_ERROR)
	{
		OPOLYGLOT_ERROR("OPolyglot::OnStartTranslatePDF Could not run the worker thread!");
		OPolyglotDialogError msg(this,_("Could not run the worker thread!"));
		return;
	}
}

void OPolyglot::OnMotionPDF(wxMouseEvent& event)
{
	if(pdfStartBox.x != -1)
	{
		documentViewPDF->Refresh();
	}
}

void OPolyglot::OnMouseWheelPDF(wxMouseEvent& event)
{
	OPOLYGLOT_DEBUG(wxT("OPolyglot::OnMouseWheelPDF event %d GetThumbPosition %d GetThumbSize %d"),event.GetWheelRotation(),vScrollPDF->GetThumbPosition(),vScrollPDF->GetRange());
	flagCalculateCurrentPage = true;
	vScrollPDF->SetThumbPosition(vScrollPDF->GetThumbPosition()+-1*event.GetWheelRotation()/10);
	documentViewPDF->Refresh();
}


void OPolyglot::OnSetCurrentPagePDF(wxSpinEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnSetCurrentPagePDF(%d)"),currentPagePDF->GetValue());
	int startPosition = 0;
	for(size_t i = 0; (i < pdf.GetCount())&&(i < static_cast<size_t>(currentPagePDF->GetValue()-1));i++)
	{
		startPosition += pdf.Item(i).GetSize().GetHeight();
		startPosition += 5;
	}
	vScrollPDF->SetThumbPosition(startPosition);
	documentViewPDF->SendSizeEvent();
}

void OPolyglot::OnDocumentZoomPDF(wxCommandEvent& event) 
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnDocumentZoomPDF %s"),DocumentZoomPDF->GetStringSelection());
	double position = 0;
	size_t numberPage = 0;
	int scrollPosition = vScrollPDF->GetThumbPosition();
	while(numberPage < pdf.GetCount())
	{
		if(scrollPosition < pdf.Item(numberPage).GetSize().GetHeight())
		{
			break;
		}
		scrollPosition -= pdf.Item(numberPage).GetSize().GetHeight();
		scrollPosition -= 5;
		numberPage++;
	}
	position = static_cast<double>(scrollPosition)/pdf.Item(numberPage).GetSize().GetHeight();
	PdfLoadPages();
	scrollPosition = 0;
	for(size_t i = 0; i < numberPage;i++)
	{
		if(0 < i)
		{
			scrollPosition += 5;
		}
		scrollPosition += pdf.Item(numberPage).GetSize().GetHeight();
	}
	scrollPosition += static_cast<int>(position*pdf.Item(numberPage).GetSize().GetHeight());
	vScrollPDF->SetThumbPosition(scrollPosition);
	flagCalculateCurrentPage = true;
	documentViewPDF->Refresh();

}

void OPolyglot::OnFinishThreadPDFTRanslator(wxThreadEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnFinishThreadPDFTRanslator"));
	this->Unbind(wxEVT_COMMAND_OPOLYGLOT_THREAD_FINISH,&OPolyglot::OnFinishThreadPDFTRanslator,this);
	wxConfig config(OPOLYGLOT_CONFIG_ARGUMENT);
	if(config.ReadBool(OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP,OPOLYGLOT_CONFIG_BOOL_STAY_ON_TOP_DEFAULT))
	{
		this->SetWindowStyle(this->GetWindowStyle()|wxSTAY_ON_TOP);
	} else
	{
		this->SetWindowStyle(this->GetWindowStyle() & (~((long)wxSTAY_ON_TOP)));
	}
	documentViewPDF->DeletePendingEvents();
	wxYield();
	documentViewPDF->Bind( wxEVT_LEFT_DOWN,  &OPolyglot::OnLeftDownPDF , this );
	documentViewPDF->Bind( wxEVT_LEFT_UP,  &OPolyglot::OnStartTranslatePDF, this );
	documentViewPDF->Bind( wxEVT_MOTION, &OPolyglot::OnMotionPDF , this );
	documentViewPDF->Bind( wxEVT_MOUSEWHEEL,  &OPolyglot::OnMouseWheelPDF , this );
	currentPagePDF->Enable(true);
	vScrollPDF->Enable(true);
	hScrollPDF->Enable(true);
	LanguageFrom->Enable(true);
	LanguageTo->Enable(true);
	buttonCaptureScreen->Enable(true);
	progress->Finish();
	ViewTranslate();
	if(checkClipboardTranslation->GetValue())
	{
		timerClipboardTranslation->Start(1500);
	}
	this->Refresh();
}

void OPolyglot::OnSize(wxSizeEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnSize(%dx%d)"),event.GetSize().GetWidth(),event.GetSize().GetHeight());
	if(notebookTranslator->IsShown())
	{
		wxConfig *config = new wxConfig(OPOLYGLOT_CONFIG_ARGUMENT);
		config->Write(OPOLYGLOT_CONFIG_INT_WIDTH,event.GetSize().GetWidth());
		config->Write(OPOLYGLOT_CONFIG_INT_HEIGHT,event.GetSize().GetHeight());
		delete config;
		
	}
	event.Skip();
}

void OPolyglot::OnClearTranslation(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnClearTranslation"));
	wxMessageDialog msg(this,wxString::Format(wxT("%s"),_("Are you sure you want to clear the translation text?")),wxT("OPolyglot"),wxYES_NO|wxNO_DEFAULT|wxICON_QUESTION);
	if(msg.ShowModal() == wxID_YES)
	{
		wxXmlDocument *doc = new wxXmlDocument();
		if(!doc->Load(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnClearTranslation error loading %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
			wxMessageDialog msg(this,wxString::Format(wxT("%s %s"),_("Error loading"),OPOLYGLOT_GET_XML_FILE_TRANSLATE),wxT("OPolyglot"),wxOK|wxICON_ERROR);
			msg.ShowModal();
			return;
		}
		for(;doc->GetRoot()->GetChildren();)
		{
			wxXmlNode *child = doc->GetRoot()->GetChildren();
			doc->GetRoot()->RemoveChild(child);
			delete child;
		}
		if(!doc->Save(OPOLYGLOT_GET_XML_FILE_TRANSLATE))
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnClearTranslation Failed to save changes %s"),OPOLYGLOT_GET_XML_FILE_TRANSLATE);
			wxMessageDialog msg(this,wxString::Format(wxT("%s %s"),_("Failed to save changes"),OPOLYGLOT_GET_XML_FILE_TRANSLATE),wxT("OPolyglot"),wxOK|wxICON_ERROR);
			msg.ShowModal();
			return;
		}
		delete doc;
		if(!wxFileName::Rmdir(OPOLYGLOT_USER_DATA_IMG,wxPATH_RMDIR_RECURSIVE))
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnClearTranslation Cannot be removed %s"),OPOLYGLOT_USER_DATA_IMG);
			wxMessageDialog msg(this,wxString::Format(wxT("%s %s"),_("Cannot be removed"),OPOLYGLOT_USER_DATA_IMG),wxT("OPolyglot"),wxOK|wxICON_ERROR);
			msg.ShowModal();
		} else
		{
			if(!wxDir::Make(OPOLYGLOT_USER_DATA_IMG))	
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::OnClearTranslation creating dir %s"),OPOLYGLOT_USER_DATA_IMG);
				wxSafeShowMessage("OPolyglot",wxString::Format(wxT("not created directory %s"),OPOLYGLOT_USER_DATA_IMG));
			}
		}

	}
	LoadXML();
	ViewTranslate();
}

void OPolyglot::OnCopySimple(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCopySimple"));
	if(flagCopyClipboardOnlyPortal)
	{
#ifdef __WXGTK__
		portalClipboardValue = textTranslate->GetValue();
		oldValueClipboard = portalClipboardValue;
		portalStartWriteClipboard();
#endif
	} else
	{
		if(wxTheClipboard->Open())
		{
			wxTheClipboard->SetData(new wxTextDataObject(textTranslate->GetValue()));
			oldValueClipboard = textTranslate->GetValue();
			wxTheClipboard->Close();
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnCopySimple Failed wxTheClipboard->Open"));
			OPolyglotDialogError ode(this,wxS("Failed wxTheClipboard->Open"));
		}
	}
}


void OPolyglot::OnCopyTranslation(wxCommandEvent& event)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::OnCopyTranslation"));
	if(flagCopyClipboardOnlyPortal)
	{
#ifdef __WXGTK__
		portalClipboardValue = textViewTranslate->GetValue();
		oldValueClipboard = portalClipboardValue;
		portalStartWriteClipboard();
#endif
	} else
	{
		if(wxTheClipboard->Open())
		{
			wxTheClipboard->SetData(new wxTextDataObject(textViewTranslate->GetValue()));
			oldValueClipboard = textViewTranslate->GetValue();
			wxTheClipboard->Close();
		} else
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::OnCopyTranslation Failed wxTheClipboard->Open"));
			OPolyglotDialogError ode(this,wxS("Failed wxTheClipboard->Open"));
		}
	}
}

void OPolyglot::CachedPdf(int startNumberPage)
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::CachedPdf %d"),startNumberPage);
	wxStopWatch sw;
	int start = startNumberPage -5;
	int stop = startNumberPage +5;
	if(start < 0)
	{
		start = 0;
	}
	if(static_cast<int>(pdf.GetCount()) < stop )
	{
		stop = static_cast<int>(pdf.GetCount());
	}
		if(!pdf.Item(startNumberPage).IsCached())
		{
			FPDF_PAGE page = FPDF_LoadPage(static_cast<FPDF_DOCUMENT>(pdfDoc),startNumberPage);
			if(!page)
			{
				OPOLYGLOT_ERROR(wxT("OPolyglot::CachedPdf failed cached %d"),startNumberPage);
				return;
			}
			FPDF_BITMAP bitmap = FPDFBitmap_CreateEx(pdf.Item(startNumberPage).GetSize().GetWidth(),pdf.Item(startNumberPage).GetSize().GetHeight(),FPDFBitmap_BGR,NULL,0);
			FPDFBitmap_FillRect(bitmap,0,0,pdf.Item(startNumberPage).GetSize().GetWidth(),pdf.Item(startNumberPage).GetSize().GetHeight(),0xffffffff);
			FPDF_RenderPageBitmap(bitmap,page,0,0,pdf.Item(startNumberPage).GetSize().GetWidth(),pdf.Item(startNumberPage).GetSize().GetHeight(),0,FPDF_ANNOT | FPDF_LCD_TEXT);
			pdf.Item(startNumberPage).SetCached(bitmap);
			FPDFBitmap_Destroy(bitmap);
			FPDF_ClosePage(page);

			
		} else
		{
			OPOLYGLOT_DEBUG(wxT("OPolyglot::CachedPdf %d is cached"),startNumberPage);
		}
	sw.Pause();
	OPOLYGLOT_DEBUG(wxT("OPolyglot::CachedPdf %ldms"),sw.Time());
}

int OPolyglot::PdfLoadPages()
{
	OPOLYGLOT_MESSAGE(wxT("OPolyglot::PdfLoadPages"));
	for(size_t i = 0; i < pdf.GetCount();i++)
	{
		//pdf.Item(i).~OPolyglotPdfPage();
	}
	pdf.Clear();
	int mulFactor = OPolyglotGetZoomMulFactor(DocumentZoomPDF->GetStringSelection());
	int divFactor = OPolyglotGetZoomDivFactor(DocumentZoomPDF->GetStringSelection());
	int size = 0;
	int maxWidth =0;
	FPDF_DOCUMENT doc = static_cast<FPDF_DOCUMENT>(pdfDoc);
	for(int i = 0; i < FPDF_GetPageCount(doc);i++)
	{
		FPDF_PAGE page = FPDF_LoadPage(doc,i);
		if(!page)
		{
			OPOLYGLOT_ERROR(wxT("OPolyglot::PdfLoadPages error load page %d"),i);
			FPDF_ClosePage(page);
			continue;
		}
		int width = FPDF_GetPageWidth(page)*documentViewPDF->GetDPI().GetWidth()*mulFactor/
			(OPOLYGLOT_FPDF_ONE_POIINT*divFactor);
		int height = FPDF_GetPageHeight(page)*documentViewPDF->GetDPI().GetHeight()*mulFactor/
			(OPOLYGLOT_FPDF_ONE_POIINT*divFactor);
		pdf.Add(OPolyglotPdfPage(width,height));
		if(maxWidth < width)
		{
			maxWidth = width;
		}
		size += height;
		if((i+1) < FPDF_GetPageCount(doc))
		{
			size += 5;
		}
		FPDF_ClosePage(page);
	}
	if(maxWidth < documentViewPDF->GetSize().GetWidth())
	{
		hScrollPDF->Show(false);
	} else
	{
		hScrollPDF->Show(true);
	}
	if(size < documentViewPDF->GetSize().GetHeight())
	{
		vScrollPDF->Show(false);
	} else
	{
		vScrollPDF->Show(true);
	}
	return size;
}

void OPolyglot::OnKeyPDF(wxKeyEvent& event)
{
	OPOLYGLOT_DEBUG(wxT("OPolyglot::OnKeyPDF"));
	switch(event.GetKeyCode())
	{
		case WXK_PAGEUP:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::OnKeyPDF PAGEUP"));
				flagCalculateCurrentPage = true;
				vScrollPDF->SetThumbPosition(vScrollPDF->GetThumbPosition()-vScrollPDF->GetThumbSize());
				documentViewPDF->Refresh();
			} else
			{
				event.Skip();
			}
			break;
		case WXK_PAGEDOWN:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::OnKeyPDF PAGEDOWN"));
				flagCalculateCurrentPage = true;
				vScrollPDF->SetThumbPosition(vScrollPDF->GetThumbPosition()+vScrollPDF->GetThumbSize());
				documentViewPDF->Refresh();
			} else
			{
				event.Skip();
			}
			break;
		case WXK_UP:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::OnKeyPDF PAGEDOWN"));
				flagCalculateCurrentPage = true;
				vScrollPDF->SetThumbPosition(vScrollPDF->GetThumbPosition()-10);
				documentViewPDF->Refresh();
			} else
			{
				event.Skip();
			}
			break;
		case WXK_DOWN:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				OPOLYGLOT_DEBUG(wxT("OPolyglot::OnKeyPDF PAGEDOWN"));
				flagCalculateCurrentPage = true;
				vScrollPDF->SetThumbPosition(vScrollPDF->GetThumbPosition()+10);
				documentViewPDF->Refresh();
			} else
			{
				event.Skip();
			}
			break;
		case WXK_LEFT:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				int value = currentPagePDF->GetValue()-1;
				currentPagePDF->SetValue(value);
				wxSpinEvent *event = new wxSpinEvent(wxEVT_SPINCTRL,currentPagePDF->GetId());
				event->SetEventObject(currentPagePDF);
				event->SetInt(value);
				wxQueueEvent(currentPagePDF->GetEventHandler(),event);
			} else
			{
				event.Skip();
			}
			break;
		case WXK_RIGHT:
			if(notebookTranslator->IsShown()&&(notebookTranslator->GetSelection() == 2)&&(pdf.GetCount()!=0))
			{
				int value = currentPagePDF->GetValue()+1;
				currentPagePDF->SetValue(value);
				wxSpinEvent *event = new wxSpinEvent(wxEVT_SPINCTRL,currentPagePDF->GetId());
				event->SetEventObject(currentPagePDF);
				event->SetInt(value);
				wxQueueEvent(currentPagePDF->GetEventHandler(),event);
			} else
			{
				event.Skip();
			}
			break;
		default:
			event.Skip();
			break;
	}
}

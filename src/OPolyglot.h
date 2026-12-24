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

#pragma once
#include <wx/timer.h>
#include <wx/dcscreen.h>
#include <wx/taskbar.h>
#include "GuiOPolyglot.h"
#include "Utils.h"
#include "OPolyglotDownload.h"
#include "OPolyglotFullscreenFrame.h"
#include <wx/dynarray.h>
#include <wx/dynlib.h>
#include <wx/thread.h>

class OPolyglotPdfPage{
	private:
		wxSize size = wxDefaultSize;
		wxBitmap bitmap;
		wxMemoryDC *memDC = nullptr;
	public:
		OPolyglotPdfPage(int width,int height);
		~OPolyglotPdfPage();
		bool IsCached();
		bool SetCached(void *fpdfBitmap);
		void ConvertFPDFToBitmap(void *fpdfBitmap,wxBitmap &bitmap);
		void ClearCached();
		wxSize GetSize();
		wxMemoryDC* GetMemoryDC();
};

WX_DECLARE_OBJARRAY(OPolyglotPdfPage,OPolyglotPdf);

class OPolyglotPdfPageDraw
{
	private:
		wxPoint position = wxDefaultPosition;
		wxPoint source =wxDefaultPosition;
		wxSize	size = wxDefaultSize;
	public:
		OPolyglotPdfPageDraw(int x,int y,int width,int height,int xSrc,int ySrc);
		wxPoint GetPosition();
		wxSize GetSize();
		wxPoint GetSourcePosition();

};

WX_DECLARE_OBJARRAY(OPolyglotPdfPageDraw,OPolyglotPdfDraw);

class OPolyglotIdLine{
	private:
		wxString idText;
		int startLine;
		int endLine;
	public:
		OPolyglotIdLine(wxString &id,int start,int end);
		int GetStart();
		int GetEnd();
		wxString GetId();
};

WX_DECLARE_OBJARRAY(OPolyglotIdLine,OPolyglotArrayIdLine);


class OPolyglot : public GuiOPolyglot , public wxThreadHelper 
{
	public:
		OPolyglot(wxEvtHandler *handler);
		~OPolyglot();
		void OnClose( wxCloseEvent& event ) wxOVERRIDE;
		void OnStartThreadTranslator(wxThreadEvent &event);
		void OnFinishThreadTranslator(wxThreadEvent &event);
		void OnScreenshot(wxThreadEvent &event);
		void OnSelectLanguageFrom( wxCommandEvent& event ) wxOVERRIDE;
		void OnSelectLanguageTo( wxCommandEvent& event ) wxOVERRIDE;
		void OnCaptureScreen(wxCommandEvent& event) wxOVERRIDE;
		void ScanLanguageFrom();
		void ScanLanguageTo();
		void OnCopyTextTranslate( wxCommandEvent& event ) ;
		void OnMenuSetup( wxCommandEvent& event )wxOVERRIDE;		
		void OnMenuAbout( wxCommandEvent& event )wxOVERRIDE;
		void OnTimeCheckClipboard(wxTimerEvent& event);
		void OnTimeStartSimpleTranslation(wxTimerEvent& event);
		void OnClipboardTranslator(wxCommandEvent& event) wxOVERRIDE;
		void OnFinishThreadClipboardTranslator(wxThreadEvent& event);
		void OnShowTranslator(wxCommandEvent& event) wxOVERRIDE;
		void OnTextSource(wxCommandEvent& event) wxOVERRIDE;
		void OnFinishThreadSimpleTranslator(wxThreadEvent& event);
		void OnDoubleClickViewTranslate(wxStyledTextEvent& event);
		void LoadXML(int oldLineCount=-1);
		void ViewTranslate();
		void OnFinishEditingTranslate(wxThreadEvent& event);
		void OnOpenPDF(wxCommandEvent& event) wxOVERRIDE;
		void OnPaintPDF(wxPaintEvent& event);
		void OnVScrollPDF(wxScrollEvent& event) wxOVERRIDE;
		void OnHScrollPDF(wxScrollEvent& event) wxOVERRIDE;
		void OnLeftDownPDF(wxMouseEvent& event);
		void OnStartTranslatePDF(wxMouseEvent& event);
		void OnMotionPDF(wxMouseEvent& event);
		void OnMouseWheelPDF(wxMouseEvent& event);
		void OnSetCurrentPagePDF(wxSpinEvent& event) ;
		void OnDocumentZoomPDF(wxCommandEvent& event) wxOVERRIDE;
		void OnFinishThreadPDFTRanslator(wxThreadEvent& event);
		void OnCloseDownloadLanguage(wxThreadEvent& event);
		void OnCloseSetup(wxThreadEvent& event);
		void OnCloseAbout(wxThreadEvent& event);
		void OnSize(wxSizeEvent& event);
		void OnClearTranslation(wxCommandEvent& event) wxOVERRIDE;
		void OnCopySimple(wxCommandEvent& event) wxOVERRIDE;
		void OnCopyTranslation(wxCommandEvent& event) wxOVERRIDE;
		int PdfLoadPages();
		void CachedPdf(int startNumberPage);
		void OnKeyPDF(wxKeyEvent& event);

	protected:
		virtual wxThread::ExitCode Entry();
	private:
		OPolyglotArrayIdLine ids;
		wxEvtHandler *handler;
		OPolyglotDialogProgress *progress;
		wxString		messageProgressThreadTranslation;
		wxMutex 		mutexProgressThreadTranslation;
		wxMutex			mutexPaintPDF;
		wxTimer 		*timerClipboardTranslation;
		wxTimer			*timerStartSimpleTranslation;
		wxString textForTranslate;
		wxString oldValueClipboard;
		wxArrayString codeTranslateLanguageFrom;
		wxString valueXML;
		wxString dataForTranslate;
		wxWindow *child = nullptr;
		bool flagCreateScreenshotOnlyPortal = true;
		bool flagCopyClipboardOnlyPortal = true;
		int 	typeThreadOPolyglot = 0;
		void	*pdfDoc=NULL;
		wxPoint pdfStartBox;
		wxPoint pdfEndBox;
		wxPoint pdfStartPage;
		wxPoint pdfEndPage;
		OPolyglotPdf pdf;
		bool flagCalculateCurrentPage = false;
		OPolyglotPdfDraw pdfDraw;
};


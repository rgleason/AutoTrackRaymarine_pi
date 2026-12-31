// Dialogs on Android: a header bar, a resize corner, and sizes that follow
// the screen.
//
// Android draws no title bar, so there is nothing to drag and no X to tap,
// and its wxWidgets does not scale fixed fonts and pixel sizes. Everything
// here is sized from OpenCPN's own dialog font, which OpenCPN sets for the
// screen and the user's font settings.
//
// For a test on a desktop, compile with OWN_TITLE_ROW defined.

#ifndef ANDROID_DIALOG_H_
#define ANDROID_DIALOG_H_

#if defined(__OCPN__ANDROID__) && !defined(OWN_TITLE_ROW)
#define OWN_TITLE_ROW
#endif

#ifdef OWN_TITLE_ROW

#include <functional>
#include <map>

#include <wx/wx.h>

namespace android_dialog {

// The part of the screen for windows: inside OpenCPN's window, so not under
// the status bar or the navigation bar.
wxRect UsableScreen();

// Puts the window at this place and size, or as near as fits on the screen.
void PlaceOnScreen(wxWindow* window, wxRect rect);

// The header bar: drag it to move the dialog, tap the X to hide it.
class TitleRow : public wxPanel {
public:
  // changed: the dialog has been moved.
  TitleRow(wxDialog* dialog, std::function<void()> changed);
  void SetCaption(const wxString& caption) { m_text->SetLabel(caption); }
  void SetColours();

private:
  void DragTo(wxPoint pos);

  wxDialog* m_dialog;
  wxStaticText* m_text;
  wxButton* m_button;
  wxPoint m_start;
};

// Call at the end of DeInit(), after the windows were deleted. Android's
// wxWidgets deletes the Qt part of a window only later, when OpenCPN has
// unloaded the plugin already. What the plugin has added to it to follow a
// finger must be gone by then, or OpenCPN crashes.
void ReleaseTouch();

// Puts a header bar above the dialog's contents and a resize corner below
// them. changed: the user has finished moving or resizing the dialog.
TitleRow* AddTitleRow(wxDialog* dialog,
                      std::function<void()> changed = std::function<void()>());

// Point size of OpenCPN's dialog font.
int DialogFontSize();

// Gives the window and its controls OpenCPN's dialog font at this size, but
// not the header bar, which stays easy to tap.
void SetTextSize(wxWindow* window, int points);

// The largest text, from smallest to largest points, with which the dialog's
// contents fit in this client size. apply(points) sets the text size and the
// sizes that depend on it. The size found is applied and returned.
int FitText(wxDialog* dialog, const wxSize& room, int smallest, int largest,
            int current, std::function<void(int)> apply);

// Least size for a control with this text in it, for a finger to hit.
wxSize TouchSize(wxWindow* control, const wxString& text);

// OpenCPN's dialog colours for its current scheme: day, dusk or night
struct Colours {
  wxColour back;   // of the dialog
  wxColour field;  // of boxes and buttons
  wxColour text;
  double light;    // 1 by day, less at dusk and night
};
Colours OpenCPNColours();

// For a dialog without colours of its own: OpenCPN's colours, and check
// boxes, radio buttons, scroll bars, number boxes and buttons that are scaled
// with the text. Call again when the colour scheme changes.
void StyleControls(wxDialog* dialog);

// For a dialog that gives its buttons and boxes their own colours. Qt's
// Android style ignores the colours set through wxWidgets, so this passes
// them on, darker at dusk and night. done: what each control has now, so that
// only changes are sent.
void SyncColours(wxWindow* window, std::map<wxWindow*, wxString>& done);

}  // namespace android_dialog

#endif  // OWN_TITLE_ROW

#endif  // ANDROID_DIALOG_H_

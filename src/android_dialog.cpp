// Dialogs on Android: see android_dialog.h

#include "android_dialog.h"

#ifdef OWN_TITLE_ROW

#include <cmath>
#include <set>
#include <cstdlib>

#include <wx/spinctrl.h>

#include "ocpn_plugin.h"

#ifdef __OCPN__ANDROID__
// Not QMouseEvent or QTouchEvent: the Qt of the Android builds lacks headers
// that those need.
#include <QtCore/QEvent>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtWidgets/QWidget>
#endif

namespace android_dialog {

namespace {

#ifdef __OCPN__ANDROID__
void SetStyle(wxWindow* window, const wxString& css) {
  QWidget* widget = static_cast<QWidget*>(window->GetHandle());
  if (!widget) return;
  widget->setAttribute(Qt::WA_StyledBackground, true);
  widget->setStyleSheet(QString::fromUtf8(css.utf8_str().data()));
}
#else
void SetStyle(wxWindow*, const wxString&) {}
#endif

// Follows one finger, or the mouse, on a window, in screen coordinates.
struct DragHandler {
  std::function<void()> start;
  std::function<void(const wxPoint&)> drag;  // how far since the start
  std::function<void()> end;
};

class FingerDrag;

// All that exist now, for ReleaseTouch()
std::set<FingerDrag*>& Drags() {
  static std::set<FingerDrag*> drags;
  return drags;
}

#ifdef __OCPN__ANDROID__
// Watches Qt's mouse events, which Qt also makes from touches. The wx mouse
// and gesture events are not reliable on Android: a label consumes the
// drags, and a pan is reported in coordinates that move with the window.
class FingerDrag : public QObject {
public:
  FingerDrag(wxWindow* window, const DragHandler& handler)
      : QObject(window->GetHandle()), m_handler(handler), m_active(false) {
    window->GetHandle()->installEventFilter(this);
    Drags().insert(this);
  }
  ~FingerDrag() override { Drags().erase(this); }

protected:
  bool eventFilter(QObject*, QEvent* event) override {
    switch (event->type()) {
      case QEvent::MouseButtonPress:
        m_active = true;
        m_origin = ::wxGetMousePosition();
        m_handler.start();
        return true;
      case QEvent::MouseMove:
        if (m_active) m_handler.drag(::wxGetMousePosition() - m_origin);
        return true;
      case QEvent::MouseButtonRelease:
        if (m_active) {
          m_active = false;
          m_handler.end();
        }
        return true;
      default:
        return false;
    }
  }

private:
  DragHandler m_handler;
  bool m_active;
  wxPoint m_origin;
};
#else
// The same with wx mouse events, for a test on a desktop
class FingerDrag : public wxEvtHandler {
public:
  FingerDrag(wxWindow* window, const DragHandler& handler)
      : m_window(window), m_handler(handler), m_active(false) {
    window->Bind(wxEVT_LEFT_DOWN, &FingerDrag::OnMouse, this);
    window->Bind(wxEVT_MOTION, &FingerDrag::OnMouse, this);
    window->Bind(wxEVT_LEFT_UP, &FingerDrag::OnMouse, this);
    window->Bind(wxEVT_MOUSE_CAPTURE_LOST,
                 [this](wxMouseCaptureLostEvent&) { m_active = false; });
    Drags().insert(this);
  }
  ~FingerDrag() override { Drags().erase(this); }

private:
  void OnMouse(wxMouseEvent& event) {
    const wxPoint pos = m_window->ClientToScreen(event.GetPosition());
    if (event.LeftDown()) {
      m_active = true;
      m_origin = pos;
      if (!m_window->HasCapture()) m_window->CaptureMouse();
      m_handler.start();
    } else if (event.LeftUp()) {
      if (m_window->HasCapture()) m_window->ReleaseMouse();
      if (m_active) m_handler.end();
      m_active = false;
    } else if (m_active) {
      m_handler.drag(pos - m_origin);
    }
  }

  wxWindow* m_window;
  DragHandler m_handler;
  bool m_active;
  wxPoint m_origin;
};
#endif

void Call(const std::function<void()>& function) {
  if (function) function();
}

// Drag it to resize the dialog, as with the corner of a desktop window
class ResizeGrip : public wxPanel {
public:
  ResizeGrip(wxDialog* dialog, std::function<void()> changed)
      : wxPanel(dialog, wxID_ANY), m_dialog(dialog) {
    // Low, but wide enough for a finger
    const int line = dialog->GetCharHeight();
    SetMinSize(wxSize(5 * line / 2, line));
    Bind(wxEVT_PAINT, &ResizeGrip::OnPaint, this);
    DragHandler handler;
    handler.start = [this]() { m_start = m_dialog->GetSize(); };
    handler.drag = [this](const wxPoint& moved) { ResizeBy(moved); };
    handler.end = [changed]() { Call(changed); };
    new FingerDrag(this, handler);
  }

private:
  void ResizeBy(const wxPoint& moved) {
    const wxRect screen = UsableScreen();
    const wxPoint pos = m_dialog->GetPosition();
    // Not smaller than the header bar and a few lines, not past the screen
    wxSize size = m_start + wxSize(moved.x, moved.y);
    size.IncTo(
        wxSize(10 * m_dialog->GetCharWidth(), 4 * m_dialog->GetCharHeight()));
    size.DecTo(wxSize(screen.GetRight() + 1 - wxMax(screen.x, pos.x),
                      screen.GetBottom() + 1 - wxMax(screen.y, pos.y)));
    if (size == m_dialog->GetSize()) return;
    m_dialog->SetSize(size);
    m_dialog->Layout();
  }

  // Three diagonal lines
  void OnPaint(wxPaintEvent&) {
    wxPaintDC dc(this);
    const wxSize size = GetClientSize();
    const int step = wxMax(3, size.y / 4);
    dc.SetPen(wxPen(OpenCPNColours().text, wxMax(1, step / 3)));
    for (int i = 1; i <= 3; i++)
      dc.DrawLine(size.x - i * step, size.y - 1, size.x - 1, size.y - i * step);
  }

  wxDialog* m_dialog;
  wxSize m_start;
};

wxString Css(const wxColour& colour) {
  return wxString::Format("#%02x%02x%02x", colour.Red(), colour.Green(),
                          colour.Blue());
}

int Luma(const wxColour& c) {
  return (299 * c.Red() + 587 * c.Green() + 114 * c.Blue()) / 1000;
}

wxColour Mix(const wxColour& a, const wxColour& b, double part) {
  return wxColour((unsigned char)wxRound(a.Red() + (b.Red() - a.Red()) * part),
                  (unsigned char)wxRound(a.Green() + (b.Green() - a.Green()) * part),
                  (unsigned char)wxRound(a.Blue() + (b.Blue() - a.Blue()) * part));
}

// How well one colour can be read on the other: 1 (not) to 21, as in the web
// accessibility guidelines, which ask for 4.5
double Contrast(const wxColour& a, const wxColour& b) {
  auto light = [](const wxColour& c) {
    auto part = [](int value) { return std::pow(value / 255.0, 2.2); };
    return 0.05 + 0.2126 * part(c.Red()) + 0.7152 * part(c.Green()) +
           0.0722 * part(c.Blue());
  };
  const double first = light(a), second = light(b);
  return wxMax(first, second) / wxMin(first, second);
}

// The text colour if it can be read on this colour, else black, or a grey
// that is just light enough, so that it does not glare at night
wxColour Readable(const wxColour& text, const wxColour& back) {
  const double enough = 4.6;
  if (Contrast(text, back) >= enough && Luma(text) <= 200) return text;
  if (Contrast(*wxBLACK, back) >= enough) return *wxBLACK;
  for (int grey = 150; grey < 255; grey += 5) {
    const wxColour ink(grey, grey, grey);
    if (Luma(back) < grey && Contrast(ink, back) >= enough) return ink;
  }
  return Contrast(*wxWHITE, back) > Contrast(*wxBLACK, back) ? *wxWHITE
                                                             : *wxBLACK;
}

wxColour Darker(const wxColour& colour, double light) {
  return Mix(*wxBLACK, colour, light);
}

wxColour Named(const wxString& name, const wxColour& otherwise) {
  wxColour colour;
  return GetGlobalColor(name, &colour) && colour.IsOk() ? colour : otherwise;
}

void ForgetBestSizes(wxWindow* window) {
  window->InvalidateBestSize();
  for (wxWindow* child : window->GetChildren()) ForgetBestSizes(child);
}

bool IsFrame(wxWindow* window) {
  return dynamic_cast<TitleRow*>(window) || dynamic_cast<ResizeGrip*>(window);
}

}  // namespace

Colours OpenCPNColours() {
  Colours c;
  c.back = Named("DILG1", wxColour(212, 208, 200));
  c.field = Named("DILG2", *wxWHITE);
  // The background is about 208 by day, 110 at dusk and 80 at night
  c.light = wxMax(0.3, wxMin(1.0, Luma(c.back) / 205.0));
  c.text = Readable(Named("DILG3", *wxBLACK), c.back);
  return c;
}

wxRect UsableScreen() {
  wxRect area = ::wxGetClientDisplayRect();
#ifdef __OCPN__ANDROID__
  // Android keeps OpenCPN's window clear of the system bars. While OpenCPN
  // starts its window may not have its size yet.
  wxWindow* canvas = GetOCPNCanvasWindow();
  wxWindow* frame = canvas ? wxGetTopLevelParent(canvas) : NULL;
  if (frame) {
    const wxRect inside(frame->ClientToScreen(wxPoint(0, 0)),
                        frame->GetClientSize());
    if (inside.width > area.width / 2 && inside.height > area.height / 2)
      area.Intersect(inside);
  }
#endif
  return area;
}

void PlaceOnScreen(wxWindow* window, wxRect rect) {
  const wxRect screen = UsableScreen();
  rect.width = wxMin(rect.width, screen.width);
  rect.height = wxMin(rect.height, screen.height);
  rect.x = wxMax(screen.x, wxMin(rect.x, screen.GetRight() + 1 - rect.width));
  rect.y = wxMax(screen.y, wxMin(rect.y, screen.GetBottom() + 1 - rect.height));
  if (rect == window->GetRect()) return;
  window->SetSize(rect);
  window->Layout();
}

void ReleaseTouch() {
  while (!Drags().empty()) delete *Drags().begin();
}

TitleRow::TitleRow(wxDialog* dialog, std::function<void()> changed)
    : wxPanel(dialog, wxID_ANY), m_dialog(dialog) {
  wxFont font = GetFont();
  font.SetWeight(wxFONTWEIGHT_BOLD);
  const int height = 8 * GetCharHeight() / 5;
  m_text = new wxStaticText(this, wxID_ANY, dialog->GetTitle(),
                            wxDefaultPosition, wxDefaultSize,
                            wxST_NO_AUTORESIZE);
  m_text->SetFont(font);
  // A long caption must not make the dialog wider
  m_text->SetMinSize(wxSize(4 * GetCharWidth(), GetCharHeight() * 5 / 4));
  m_button = new wxButton(this, wxID_ANY, "X", wxDefaultPosition,
                          wxSize(height, height));
  m_button->SetFont(font);
  m_button->SetMinSize(wxSize(height, height));

  wxBoxSizer* sizer = new wxBoxSizer(wxHORIZONTAL);
  sizer->Add(m_text, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, GetCharWidth());
  sizer->Add(m_button, 0, wxALIGN_CENTER_VERTICAL);
  SetSizer(sizer);

  // The dialogs are kept and shown again, so the X only hides them
  m_button->Bind(wxEVT_BUTTON, [dialog](wxCommandEvent&) {
    if (dialog->IsModal())
      dialog->EndModal(wxID_CANCEL);
    else
      dialog->Hide();
  });
  SetColours();

  DragHandler handler;
  handler.start = [this]() { m_start = m_dialog->GetPosition(); };
  handler.drag = [this](const wxPoint& moved) { DragTo(m_start + moved); };
  handler.end = [changed]() { Call(changed); };
  // The caption and the space around it both move the dialog
  new FingerDrag(m_text, handler);
  new FingerDrag(this, handler);
}

void TitleRow::SetColours() {
  const Colours c = OpenCPNColours();
  const wxColour bar = Mix(c.back, c.text, 0.15);
  const wxColour text = Readable(c.text, bar);
  SetBackgroundColour(bar);
  m_text->SetForegroundColour(text);
  SetStyle(this, "background-color: " + Css(bar) + ";");
  SetStyle(m_text, "background: transparent; color: " + Css(text) + ";");
  SetStyle(m_button,
           "QPushButton { background-color: " + Css(bar) + "; color: " +
               Css(text) +
               "; border: 1px solid #808080; border-radius: 4px; padding: 0px;"
               " min-height: 0px; } "
               "QPushButton:pressed { background-color: " +
               Css(Mix(bar, text, 0.25)) + "; }");
  Refresh();
}

void TitleRow::DragTo(wxPoint pos) {
  const wxRect screen = UsableScreen();
  const wxSize size = m_dialog->GetSize();
  // A dialog wider than the screen can be pulled left to reach the X. The
  // header bar itself always stays on the screen.
  const int spare = screen.width - size.x;
  pos.x = wxMax(screen.x + wxMin(0, spare),
                wxMin(pos.x, screen.x + wxMax(0, spare)));
  pos.y =
      wxMax(screen.y, wxMin(pos.y, screen.GetBottom() + 1 - GetSize().y));
  if (pos != m_dialog->GetPosition()) m_dialog->Move(pos);
}

TitleRow* AddTitleRow(wxDialog* dialog, std::function<void()> changed) {
#ifdef __OCPN__ANDROID__
  // The dialog's own pan gesture would take the drags on the header bar
  dialog->GetHandle()->ungrabGesture(Qt::PanGesture);
#endif
  wxFont font = dialog->GetFont();
  font.SetPointSize(DialogFontSize());
  dialog->SetFont(font);

  TitleRow* row = new TitleRow(dialog, changed);
  wxSizer* contents = dialog->GetSizer();
  dialog->SetSizer(NULL, false);
  wxBoxSizer* outer = new wxBoxSizer(wxVERTICAL);
  outer->Add(row, 0, wxEXPAND);
  outer->Add(contents, 1, wxEXPAND);
  outer->Add(new ResizeGrip(dialog, changed), 0, wxALIGN_RIGHT);
  dialog->SetSizer(outer);
  dialog->SetMinSize(wxDefaultSize);
  return row;
}

int DialogFontSize() {
  const wxFont* font = GetOCPNScaledFont_PlugIn("Dialog", 0);
  return font && font->IsOk() ? wxMax(1, font->GetPointSize()) : 10;
}

void SetTextSize(wxWindow* window, int points) {
  if (IsFrame(window)) return;
  // Do not use the size of this font: Android's wxWidgets returns the system
  // font, whatever was set, and its point size can be -1.
  wxFont font = window->GetFont();
  const wxFont* base = GetOCPNScaledFont_PlugIn("Dialog", 0);
  if (base && base->IsOk()) font.SetFaceName(base->GetFaceName());
  font.SetPointSize(wxMax(1, points));
  window->SetFont(font);
  for (wxWindow* child : window->GetChildren())
    if (!child->IsTopLevel()) SetTextSize(child, points);
}

int FitText(wxDialog* dialog, const wxSize& room, int smallest, int largest,
            int current, std::function<void(int)> apply) {
  smallest = wxMax(1, smallest);
  largest = wxMax(smallest, largest);
  auto measure = [&](int points) {
    apply(points);
    ForgetBestSizes(dialog);
    return dialog->GetSizer()->GetMinSize();
  };
  int points = wxMax(smallest, wxMin(current, largest));
  wxSize need = measure(points);
  // About the right size, then down until it fits
  const double ratio = wxMin((double)room.x / wxMax(1, need.x),
                             (double)room.y / wxMax(1, need.y));
  points = wxMax(smallest, wxMin((int)(points * ratio) + 2, largest));
  need = measure(points);
  while (points > smallest && (need.x > room.x || need.y > room.y))
    need = measure(--points);
  dialog->Layout();
  return points;
}

wxSize TouchSize(wxWindow* control, const wxString& text) {
  int width, height;
  control->GetTextExtent(text, &width, &height);
  return wxSize(width + 3 * control->GetCharWidth(), height * 8 / 5);
}

void StyleControls(wxDialog* dialog) {
  // In proportion to the height of a line of text. No font sizes, so that
  // the controls keep the dialog font.
  const int h = dialog->GetCharHeight();
  const Colours c = OpenCPNColours();
  const wxString back = Css(c.back), field = Css(c.field), text = Css(c.text);
  const wxString handle = Css(Mix(c.back, c.text, 0.4));
  const wxString grey = Css(Mix(c.back, c.text, 0.5));
  const wxString line = "border: 1px solid " + grey + ";";
  wxString css;
  css << "QWidget { background-color: " << back << "; color: " << text << "; }"
      << "QLineEdit, QSpinBox, QTextEdit, QPlainTextEdit, QPushButton {"
      << " background-color: " << field << "; color: "
      << Css(Readable(c.text, c.field)) << "; " << line
      << " selection-background-color: #0078d7;"
      << " selection-color: #ffffff; }"
      << "QPushButton { border-radius: " << h / 4 << "px; }"
      << "QPushButton:pressed { background-color: " << handle << "; }"
      << "QPushButton:disabled { color: " << grey << "; }";
  css << "QScrollBar:vertical { border: 0px; background: " << back
      << "; width: " << h
      << "px; margin: 0px; }"
      << "QScrollBar:horizontal { border: 0px; background: " << back
      << "; height: " << h << "px; margin: 0px; }"
      << "QScrollBar::handle:vertical { background: " << handle
      << "; min-height: "
      << 2 * h << "px; border-radius: " << h / 3 << "px; }"
      << "QScrollBar::handle:horizontal { background: " << handle
      << "; min-width: "
      << 2 * h << "px; border-radius: " << h / 3 << "px; }"
      << "QScrollBar::add-line, QScrollBar::sub-line { width: 0px;"
      << " height: 0px; border: 0px; }"
      << "QCheckBox, QRadioButton { spacing: " << h / 2 << "px; }"
      << "QCheckBox::indicator, QRadioButton::indicator { width: " << h * 6 / 5
      << "px; height: " << h * 6 / 5 << "px; border: " << wxMax(1, h / 12)
      << "px solid " << text << "; background-color: " << field << "; }"
      << "QRadioButton::indicator { border-radius: " << h * 3 / 5 << "px; }"
      // Checked: a filled box, or a dot in the circle
      << "QCheckBox::indicator:checked { background-color: #0078d7; }"
      << "QRadioButton::indicator:checked { background-color:"
      << " qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5,"
      << " stop:0 #0078d7, stop:0.55 #0078d7, stop:0.6 " << field
      << ", stop:1 " << field << "); }"
      << "QSpinBox { min-height: " << h * 8 / 5 << "px; }"
      << "QPushButton { padding: " << h / 5 << "px " << h / 2
      << "px; min-height: " << h << "px; }";
  SetStyle(dialog, css);
}

void SyncColours(wxWindow* window, std::map<wxWindow*, wxString>& done) {
  if (IsFrame(window)) return;
  const Colours c = OpenCPNColours();
  wxColour back = window->GetBackgroundColour();
  wxColour text = window->GetForegroundColour();
  wxString css;
  if (back.IsOk() && text.IsOk()) {
    if (window->IsTopLevel()) {
      back = c.back;
      text = c.text;
    }
    const wxColour shown =
        window->IsTopLevel() ? back : Darker(back, c.light);
    const wxColour ink = Readable(text, shown);
    // Switched off: paler, but still its own colour and readable
    const wxColour pale = Mix(shown, c.back, 0.5);
    const wxColour paleInk = Mix(Readable(text, pale), pale, 0.25);
    const wxString colours =
        "background-color: " + Css(shown) + "; color: " + Css(ink) + ";";
    if (window->IsTopLevel()) {
      css = "QDialog { " + colours + " }";
    } else if (wxDynamicCast(window, wxButton)) {
      // The border is what makes Qt draw the button from the style sheet
      css = "QPushButton { " + colours +
            " border: 1px solid #808080; border-radius: 4px; padding: 0px;"
            " min-height: 0px; } "
            "QPushButton:pressed { background-color: " +
            Css(Mix(shown, ink, 0.25)) +
            "; } "
            "QPushButton:disabled { background-color: " +
            Css(pale) + "; color: " + Css(paleInk) + "; }";
    } else if (wxDynamicCast(window, wxTextCtrl)) {
      css = colours + " border: 1px solid #808080; padding: 0px;";
    }
  }
  if (!css.empty() && done[window] != css) {
    done[window] = css;
    SetStyle(window, css);
  }
  for (wxWindow* child : window->GetChildren())
    if (!child->IsTopLevel()) SyncColours(child, done);
}

}  // namespace android_dialog

#endif  // OWN_TITLE_ROW

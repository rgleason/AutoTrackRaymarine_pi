
/******************************************************************************
*
* Project:  OpenCPN
* Purpose:  AutoTrackRaymarine plugin
* Author:   Douwe Fokkema
*           David Register 
*
***************************************************************************
*   Copyright (C) 2019 by Douwe Fokkema                                   *
*                         David Register                                  *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 3 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
*   This program is distributed in the hope that it will be useful,       *
*   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
*   GNU General Public License for more details.                          *
*                                                                         *
*   You should have received a copy of the GNU General Public License     *
*   along with this program; if not, write to the                         *
*   Free Software Foundation, Inc.,                                       *
*   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301,  USA.         *
***************************************************************************
*/

#include "Info.h"
#include "AutotrackInfoUI.h"
#include "AutoTrackRaymarine_pi.h"

void InfoDialog::UpdateInfo() {
  if (m_pi->m_pilot_state == TRACKING) TextStatus11->SetValue(_("Tracking"));
  if (m_pi->m_pilot_state == AUTO) {
    TextStatus11->SetValue(_("Auto"));
  }
  if (m_pi->m_pilot_state == STANDBY) {
    TextStatus11->SetValue(_("Standby"));
  }
  wxString pilot_heading;
  if (m_pi->m_pilot_heading == -1. ||
      isnan(m_pi->m_pilot_heading) || m_pi->m_pilot_state == STANDBY) {
    pilot_heading = "----";
  } else {
    pilot_heading << wxString::Format(wxString("%4.1f", wxConvUTF8),
                                      m_pi->m_pilot_heading);
  }
  TextStatus14->SetValue(pilot_heading);
  wxString heading;
  if (isnan(m_pi->m_vessel_heading)) {
    heading = "----";
  } else if (isnan(m_pi->m_var)) {
    heading = _("no variation");
    TextStatus12->SetForegroundColour(wxColour(255, 255, 255));
    TextStatus12->SetBackgroundColour(wxColour(0, 0, 0));
  } else {
    heading << wxString::Format(wxString("%4.1f", wxConvUTF8),
                                m_pi->m_vessel_heading);
    TextStatus12->SetForegroundColour(wxColour(0, 0, 0));
    TextStatus12->SetBackgroundColour(wxColour(255, 255, 255));
  }
  TextStatus12->SetValue(heading);
  wxString xte;
  if (m_pi->m_XTE == 100000.) {
    xte = "----";
  } else {
    xte << wxString::Format(wxString("%6.1f", wxConvUTF8), m_pi->m_XTE);
  }
  TextStatus121->SetValue(xte);
#ifdef OWN_TITLE_ROW
  // The screen was turned, or OpenCPN's window got its size after the start
  if (IsShown() && m_screen != android_dialog::UsableScreen()) Place();
#endif
}

void InfoDialog::OnAuto(wxCommandEvent& event) {
    if (!m_pi->m_pilot_seen) {
        LOG_INFO(wxT("Pilot not seen"));
        m_pi->ShowErrorDialog();
        m_pi->DisplayErrorText(_("Pilot not seen"));
    }
  m_pi->SetPilotAuto();   // sent auto command to pilot
  m_pi->SetAuto();
}


void InfoDialog::OnStandby(wxCommandEvent& event) {
    if (!m_pi->m_pilot_seen) {
        m_pi->ShowErrorDialog();
        m_pi->DisplayErrorText(_("Pilot not seen"));
    }
  
  m_pi->SetPilotStandby();
  m_pi->SetStandby();
  
     /* std::shared_ptr <std::vector<uint8_t>> payload(new std::vector<uint8_t> ({ 1, 0xa9, 0x5d, 0xff, 0x7f, 0xff, 0x7f, 0xfd }));
      wxLogMessage(wxT("payload , %0x, %0x, %0x"), payload->at(0), payload->at(1), payload->at(2));
  int PGN = 127250;
  WriteCommDriverN2K(m_pi->m_handleN2k, PGN,
      255, 6, payload);*/
}

void InfoDialog::EnableHeadingButtons(bool show) {
  if (show) {
    buttonDecOne->Enable();
    buttonIncOne->Enable();
    buttonDecTen->Enable();
    buttonIncTen->Enable();
  }
  else {
    buttonDecOne->Disable();
    buttonIncOne->Disable();
    buttonDecTen->Disable();
    buttonIncTen->Disable();
  }
}

void InfoDialog::EnableTrackButton(bool enable) {
  if (enable /*&& m_pi->m_route_active*/) {
    buttonTrack->Enable();
  }
  else {
    buttonTrack->Disable();
  }
}

void InfoDialog::OnTracking(wxCommandEvent& event) {
  if (m_pi->m_route_active) {
      if (!m_pi->m_pilot_seen) {
          m_pi->ShowErrorDialog();
          m_pi->DisplayErrorText(_("Pilot not seen"));
      }

    if (m_pi->m_pilot_state == STANDBY) {
      m_pi->SetAuto();
      m_pi->SetPilotAuto();
    }
    m_pi->SetTracking();
  }
  else if (m_pi->m_variation_seen && !m_pi->m_route_active){
      m_pi->ShowErrorDialog();
      m_pi->DisplayErrorText(_("No active route"));
  }
}

void InfoDialog::OnMinusTen(wxCommandEvent& event) {
m_pi->ChangePilotHeading(-10);
}

void InfoDialog::OnPlusTen(wxCommandEvent& event) {
  m_pi->ChangePilotHeading(10);
}

void InfoDialog::OnMinusOne(wxCommandEvent& event) {
  m_pi->ChangePilotHeading(-1);
}

void InfoDialog::OnPlusOne(wxCommandEvent& event) {
  m_pi->ChangePilotHeading(1);
}

#ifdef OWN_TITLE_ROW
void InfoDialog::SetUpForAndroid() {
  m_titleRow = android_dialog::AddTitleRow(this, [this]() { OnUserChange(); });

  // The buttons and boxes fill the window, whatever its size
  wxSizer* contents = StaticLine1->GetContainingSizer();
  for (wxSizerItem* item : contents->GetChildren()) {
    wxGridSizer* grid = wxDynamicCast(item->GetSizer(), wxGridSizer);
    if (!grid) continue;
    item->SetFlag(wxEXPAND | wxLEFT | wxRIGHT);
    item->SetProportion(grid->GetCols() == 2 ? 4 : 1);
    for (wxSizerItem* cell : grid->GetChildren()) {
      cell->SetFlag(wxEXPAND | wxALL);
      cell->SetBorder(3);
    }
  }
  // Values only: a tap must not open the keyboard
  wxTextCtrl* values[] = {TextStatus11, TextStatus12, TextStatus14,
                          TextStatus121};
  for (wxTextCtrl* value : values) value->SetEditable(false);
  // The layout uses system colours here, which Android does not have
  TextStatus11->SetBackgroundColour(wxColour(255, 255, 225));
  wxButton* steps[] = {buttonDecOne, buttonDecTen, buttonIncTen, buttonIncOne};
  for (wxButton* step : steps) {
    step->SetForegroundColour(*wxBLACK);
    step->SetBackgroundColour(wxColour(255, 192, 64));
  }

  // First time: small, to leave the chart free, at its top right
  const wxRect screen = android_dialog::UsableScreen();
  m_points = android_dialog::FitText(
      this, wxSize(screen.width / 2, screen.height / 2),
      android_dialog::DialogFontSize() * 4 / 10,
      android_dialog::DialogFontSize() * 7 / 10,
      android_dialog::DialogFontSize() * 7 / 10,
      [this](int points) { SetControlSizes(points); });
  const wxSize size = ClientToWindowSize(GetSizer()->GetMinSize());
  m_wanted = wxRect(wxPoint(screen.GetRight() + 1 - size.x, screen.y), size);

  // Where the user left it. Not the AndroidX and so on of version 2.3.11,
  // which had a dialog that was too large.
  wxFileConfig* pConf = GetOCPNConfigObject();
  pConf->SetPath(_T("/Settings/AutoTrackRaymarine"));
  long x, y, width, height;
  if (pConf->Read("InfoX", &x) && pConf->Read("InfoY", &y) &&
      pConf->Read("InfoWidth", &width) &&
      pConf->Read("InfoHeight", &height) && width > 0 && height > 0)
    m_wanted = wxRect(x, y, width, height);
  Place();

  // The plugin recolours the buttons and boxes as the pilot's state changes
  Bind(wxEVT_IDLE, [this](wxIdleEvent& event) {
    android_dialog::SyncColours(this, m_colours);
    event.Skip();
  });
  android_dialog::SyncColours(this, m_colours);
}

void InfoDialog::SetColours() {
  m_titleRow->SetColours();
  android_dialog::SyncColours(this, m_colours);
  Refresh();
}

void InfoDialog::SetControlSizes(int points) {
  android_dialog::SetTextSize(this, points);
  wxTextCtrl* names[] = {pilot_state, heading, track, XTE};
  for (wxTextCtrl* name : names)
    name->SetMinSize(android_dialog::TouchSize(name, name->GetValue()));
  wxTextCtrl* values[] = {TextStatus11, TextStatus12, TextStatus14,
                          TextStatus121};
  for (wxTextCtrl* value : values)
    value->SetMinSize(android_dialog::TouchSize(value, _("no variation")));
  wxButton* buttons[] = {buttonAuto,   buttonStandby, buttonTrack,
                         buttonDecOne, buttonDecTen,  buttonIncTen,
                         buttonIncOne};
  for (wxButton* button : buttons) {
    android_dialog::SetTextSize(button, wxRound(points * 1.1));
    button->SetMinSize(android_dialog::TouchSize(button, button->GetLabel()));
  }
}

void InfoDialog::Place() {
  m_screen = android_dialog::UsableScreen();
  android_dialog::PlaceOnScreen(this, m_wanted);
  const wxSize room = GetClientSize();
  if (room == m_fitted) return;
  m_fitted = room;
  // Text as large as the window has room for
  const int normal = android_dialog::DialogFontSize();
  m_points = android_dialog::FitText(
      this, room, normal * 3 / 10, normal * 3, m_points,
      [this](int points) { SetControlSizes(points); });
  // Not so small that buttons or boxes disappear
  wxSize size = GetSizer()->GetMinSize();
  size.IncTo(room);
  if (size == room) return;
  m_wanted.SetSize(ClientToWindowSize(size));
  android_dialog::PlaceOnScreen(this, m_wanted);
  m_fitted = GetClientSize();
}

void InfoDialog::OnUserChange() {
  m_wanted = GetRect();
  Place();
  // Saved now: Android may end OpenCPN without closing the plugins
  wxFileConfig* pConf = GetOCPNConfigObject();
  pConf->SetPath(_T("/Settings/AutoTrackRaymarine"));
  pConf->Write("InfoX", (long)m_wanted.x);
  pConf->Write("InfoY", (long)m_wanted.y);
  pConf->Write("InfoWidth", (long)m_wanted.width);
  pConf->Write("InfoHeight", (long)m_wanted.height);
}

bool InfoDialog::Show(bool show) {
  if (show) Place();
  return m_dialog::Show(show);
}
#endif

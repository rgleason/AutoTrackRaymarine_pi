/******************************************************************************
 *
 * Project:  OpenCPN
 * Purpose:  AutoTrackRaymarine plugin
 * Author:   Douwe Fokkema
 *          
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

#include "PreferencesDialog.h"
#include "android_dialog.h"
//#include "AutoTrackRaymarine_pi.h"


bool PreferencesDialog::Show( bool show )

{
    if(show) {
        // load preferences
        AutoTrackRaymarine_pi::preferences &p = m_pi.m_prefs;
        m_sMaxAngle1->SetValue(p.max_angle);
        m_sensitivity->SetValue(p.sensitivity);
        m_checkBox1->SetValue(g_verbose);
        m_textCtrl1->SetValue(wxString::FromCDouble(p.p_factor, 4));
        m_textCtrl2->SetValue(wxString::FromCDouble(p.i_factor, 4));
        m_textCtrl3->SetValue(wxString::FromCDouble(p.d_factor, 4));
#ifdef OWN_TITLE_ROW
        // The screen may have been turned since the last time
        android_dialog::PlaceOnScreen(this, GetRect());
#endif
    }
    return PreferencesDialogBase::Show(show);
}


void PreferencesDialog::OnCancel( wxCommandEvent& event )
{
    if(IsModal())
        EndModal(wxID_CANCEL);
    Hide();
}

void PreferencesDialog::OnOk( wxCommandEvent& event )
{
    AutoTrackRaymarine_pi::preferences &p = m_pi.m_prefs;
    p.max_angle = m_sMaxAngle1->GetValue();
    p.sensitivity = m_sensitivity->GetValue();
    g_verbose = m_checkBox1->GetValue();
    wxString temp = m_textCtrl1->GetValue();  // Proportional
    ParseNumber(temp, &p.p_factor);
    temp = m_textCtrl2->GetValue(); // Integral
    ParseNumber(temp, &p.i_factor);
    temp = m_textCtrl3->GetValue();  // Differential
    ParseNumber(temp, &p.d_factor);
    Hide();
}

void PreferencesDialog::OnDefault(wxCommandEvent& event) {
  wxString temp = P_FACTOR;
  m_textCtrl1->SetValue(temp);
  temp = I_FACTOR;
  m_textCtrl2->SetValue(temp);
  temp = D_FACTOR;
  m_textCtrl3->SetValue(temp);
}

PreferencesDialog::~PreferencesDialog() {
};

// The boxes in one column. Each setting has a sizer of its own, so give all
// labels the width of the widest one, in any language and font.
void PreferencesDialog::AlignLabels() {
  wxStaticText* labels[] = {m_staticText101,    m_staticText1011,
                            m_staticText10111,  m_staticText101111,
                            m_staticText101112, m_staticText101113};
  int widest = 0;
  for (wxStaticText* label : labels)
    widest = wxMax(widest, label->GetTextExtent(label->GetLabel()).x);
  for (wxStaticText* label : labels)
    label->SetMinSize(wxSize(widest + GetCharWidth(), -1));
}

#ifdef OWN_TITLE_ROW
void PreferencesDialog::SetColours() {
  m_titleRow->SetColours();
  android_dialog::StyleControls(this);
  Refresh();
}

void PreferencesDialog::SetUpForAndroid() {
  using namespace android_dialog;
  m_titleRow = AddTitleRow(this);
  SetTextSize(this, DialogFontSize());
  StyleControls(this);

  // Boxes wide and high enough for the numbers at this text size
  const int step = GetCharHeight();
  wxSpinCtrl* spins[] = {m_sMaxAngle1, m_sensitivity};
  for (wxSpinCtrl* spin : spins)
    spin->SetMinSize(TouchSize(spin, "0000") + wxSize(3 * step, 0));
  wxTextCtrl* texts[] = {m_textCtrl1, m_textCtrl2, m_textCtrl3};
  for (wxTextCtrl* text : texts)
    text->SetMinSize(TouchSize(text, "0000.0000"));
  m_checkBox1->SetMinSize(wxSize(2 * step, 2 * step));
  wxButton* buttons[] = {m_button1, m_sdbSizer1OK, m_sdbSizer1Cancel};
  for (wxButton* button : buttons) {
    wxSize size = TouchSize(button, button->GetLabel());
    size.IncTo(button->GetBestSize());
    button->SetMinSize(size);
  }
  AlignLabels();
  // The one long line sets the width of the page
  const wxRect screen = UsableScreen();
  m_staticText1011131->Wrap(
      wxMin(30 * GetCharWidth(), screen.width * 5 / 10));

  // As large as the settings need, if the screen has room for that
  m_page->SetScrollRate(wxMax(1, step / 2), wxMax(1, step / 2));
  const wxSize page = m_page->GetSizer()->GetMinSize();
  m_page->SetMinSize(wxSize(page.x + 3 * step / 2, page.y + step / 2));
  wxSize size = ClientToWindowSize(GetSizer()->GetMinSize());
  m_page->SetMinSize(wxSize(1, 1));  // it may be made smaller
  size.DecTo(wxSize(screen.width * 95 / 100, screen.height * 95 / 100));
  PlaceOnScreen(this, wxRect(screen.x + (screen.width - size.x) / 2,
                             screen.y + (screen.height - size.y) / 2, size.x,
                             size.y));
  Layout();
  m_page->FitInside();
}
#endif

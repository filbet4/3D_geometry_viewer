#include "GUIMyFrame1.h"
#include <vector>
#include <fstream>
#include "vecmat.h"
#include <cmath> 
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Point {
    float x, y, z;
    Point(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

struct Color {
    int R, G, B;
    Color(int _R, int _G, int _B) : R(_R), G(_G), B(_B) {}
};

struct Segment {
    Point begin, end;
    Color color;
    Segment(Point _begin, Point _end, Color _color) : begin(_begin), end(_end), color(_color) {}
};

std::vector<Segment> data;


const int INSIDE = 0; // 0000
const int LEFT = 1;   // 0001
const int RIGHT = 2;  // 0010
const int BOTTOM = 4; // 0100
const int TOP = 8;    // 1000

const double X_MIN = -1.0;
const double X_MAX = 1.0;
const double Y_MIN = -1.0;
const double Y_MAX = 1.0;
const double EPSILON = 1e-6; 

int ComputeOutCode(double x, double y)
{
    int code = INSIDE;
    if (x < X_MIN)
        code |= LEFT;
    else if (x > X_MAX)
        code |= RIGHT;

    if (y < Y_MIN)
        code |= BOTTOM;
    else if (y > Y_MAX)
        code |= TOP;

    return code;
}

bool CohenSutherlandLineClip(Vector4& p1, Vector4& p2)
{
    double x1 = p1.data[0], y1 = p1.data[1];
    double x2 = p2.data[0], y2 = p2.data[1];

    int code1 = ComputeOutCode(x1, y1);
    int code2 = ComputeOutCode(x2, y2);

    bool accept = false;

    while (true)
    {
        if ((code1 == 0) && (code2 == 0))
        {
            accept = true;
            break;
        }
        else if (code1 & code2)
        {
            break;
        }
        else
        {
            int code_out = code1 ? code1 : code2;
            double x = 0.0, y = 0.0;
            double dx = x2 - x1;
            double dy = y2 - y1;

            if (code_out & TOP) 
            {
                if (std::abs(dy) < EPSILON) break;
                x = x1 + dx * (Y_MAX - y1) / dy;
                y = Y_MAX;
            }
            else if (code_out & BOTTOM) // Przeciêcie z Y_MIN
            {
                if (std::abs(dy) < EPSILON) break;
                x = x1 + dx * (Y_MIN - y1) / dy;
                y = Y_MIN;
            }
            else if (code_out & RIGHT) // Przeciêcie z X_MAX
            {
                if (std::abs(dx) < EPSILON) break;
                y = y1 + dy * (X_MAX - x1) / dx;
                x = X_MAX;
            }
            else if (code_out & LEFT) // Przeciêcie z X_MIN
            {
                if (std::abs(dx) < EPSILON) break;
                y = y1 + dy * (X_MIN - x1) / dx;
                x = X_MIN;
            }

            // Zast¹pienie punktu poza rzutni¹ nowym punktem przeciêcia
            if (code_out == code1)
            {
                x1 = x; y1 = y;
                code1 = ComputeOutCode(x1, y1);
                p1.data[0] = x; p1.data[1] = y; // Aktualizacja wektora
            }
            else
            {
                x2 = x; y2 = y;
                code2 = ComputeOutCode(x2, y2);
                p2.data[0] = x; p2.data[1] = y; // Aktualizacja wektora
            }
        }
    }
    return accept;
}

// --- 3. METODY KLASY GUIMyFrame1 ---

GUIMyFrame1::GUIMyFrame1(wxWindow* parent)
    :
    MyFrame1(parent)
{
    m_button_load_geometry->SetLabel(_("Wczytaj Geometri\u0119"));
    m_staticText25->SetLabel(_("Obr\u00F3t X:"));
    m_staticText27->SetLabel(_("Obr\u00F3t Y:"));
    m_staticText29->SetLabel(_("Obr\u00F3t Z:"));

    WxSB_TranslationX->SetRange(0, 200); WxSB_TranslationX->SetValue(100);
    WxSB_TranslationY->SetRange(0, 200); WxSB_TranslationY->SetValue(100);
    WxSB_TranslationZ->SetRange(0, 200); WxSB_TranslationZ->SetValue(100);

    WxSB_RotateX->SetRange(0, 360); WxSB_RotateX->SetValue(0);
    WxSB_RotateY->SetRange(0, 360); WxSB_RotateY->SetValue(0);
    WxSB_RotateZ->SetRange(0, 360); WxSB_RotateZ->SetValue(0);

    WxSB_ScaleX->SetRange(1, 200); WxSB_ScaleX->SetValue(100);
    WxSB_ScaleY->SetRange(1, 200); WxSB_ScaleY->SetValue(100);
    WxSB_ScaleZ->SetRange(1, 200); WxSB_ScaleZ->SetValue(100);
}

void GUIMyFrame1::WxPanel_Repaint(wxUpdateUIEvent& event)
{
    Repaint();
}

void GUIMyFrame1::m_button_load_geometry_click(wxCommandEvent& event)
{
    wxFileDialog WxOpenFileDialog(this, wxT("Choose a file"), wxT(""), wxT(""), wxT("Geometry file (*.geo)|*.geo"), wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (WxOpenFileDialog.ShowModal() == wxID_OK)
    {
        double x1, y1, z1, x2, y2, z2;
        int r, g, b;

        std::ifstream in(WxOpenFileDialog.GetPath().ToAscii());
        if (in.is_open())
        {
            data.clear();
            while (!in.eof())
            {
                in >> x1 >> y1 >> z1 >> x2 >> y2 >> z2 >> r >> g >> b;
                data.push_back(Segment(Point(x1, y1, z1), Point(x2, y2, z2), Color(r, g, b)));
            }
            in.close();
        }
        Repaint();
    }
}

void GUIMyFrame1::Scrolls_Updated(wxScrollEvent& event)
{
    WxST_TranslationX->SetLabel(wxString::Format(wxT("%g"), (WxSB_TranslationX->GetValue() - 100) / 50.0));
    WxST_TranslationY->SetLabel(wxString::Format(wxT("%g"), (WxSB_TranslationY->GetValue() - 100) / 50.0));
    WxST_TranslationZ->SetLabel(wxString::Format(wxT("%g"), (WxSB_TranslationZ->GetValue() - 100) / 50.0));

    WxST_RotateX->SetLabel(wxString::Format(wxT("%d"), WxSB_RotateX->GetValue()));
    WxST_RotateY->SetLabel(wxString::Format(wxT("%d"), WxSB_RotateY->GetValue()));
    WxST_RotateZ->SetLabel(wxString::Format(wxT("%d"), WxSB_RotateZ->GetValue()));

    WxST_ScaleX->SetLabel(wxString::Format(wxT("%g"), WxSB_ScaleX->GetValue() / 100.0));
    WxST_ScaleY->SetLabel(wxString::Format(wxT("%g"), WxSB_ScaleY->GetValue() / 100.0));
    WxST_ScaleZ->SetLabel(wxString::Format(wxT("%g"), WxSB_ScaleZ->GetValue() / 100.0));

    Repaint();
}


void GUIMyFrame1::Repaint()
{
    wxClientDC dc(WxPanel);
    wxBufferedDC dcBuffer(&dc, WxPanel->GetSize());
    dcBuffer.SetBackground(*wxWHITE_BRUSH);
    dcBuffer.Clear();

    if (data.empty()) return;


    double Tx = (WxSB_TranslationX->GetValue() - 100) / 50.0;
    double Ty = (WxSB_TranslationY->GetValue() - 100) / 50.0;
    double Tz = (WxSB_TranslationZ->GetValue() - 100) / 50.0;

    double scale_factor = M_PI / 180.0;
    double Rx = WxSB_RotateX->GetValue() * scale_factor;
    double Ry = WxSB_RotateY->GetValue() * scale_factor;
    double Rz = WxSB_RotateZ->GetValue() * scale_factor;

    double Sx = WxSB_ScaleX->GetValue() / 100.0;
    double Sy = WxSB_ScaleY->GetValue() / 100.0;
    double Sz = WxSB_ScaleZ->GetValue() / 100.0;


    Matrix4 S, R_x, R_y, R_z, R, T, P;

    S.SetIdentity(); R_x.SetIdentity(); R_y.SetIdentity();
    R_z.SetIdentity(); T.SetIdentity(); P.SetIdentity();

    const double GLOBAL_SCALE = 10.0;

    S.data[0][0] = Sx * GLOBAL_SCALE;
    S.data[1][1] = Sy * GLOBAL_SCALE;
    S.data[2][2] = Sz * GLOBAL_SCALE;

    R_x.data[1][1] = cos(Rx); R_x.data[1][2] = -sin(Rx);
    R_x.data[2][1] = sin(Rx); R_x.data[2][2] = cos(Rx);
    R_y.data[0][0] = cos(Ry); R_y.data[0][2] = sin(Ry);
    R_y.data[2][0] = -sin(Ry); R_y.data[2][2] = cos(Ry);
    R_z.data[0][0] = cos(Rz); R_z.data[0][1] = -sin(Rz);
    R_z.data[1][0] = sin(Rz); R_z.data[1][1] = cos(Rz);
    R = R_z * R_y * R_x;

    T.data[0][3] = Tx; T.data[1][3] = Ty; T.data[2][3] = Tz;

    double D = 1.0;
    if (D == 0.0) D = 0.001;
    P.data[3][2] = 1.0 / D;

    Matrix4 M = P * T * R * S;


    int width = WxPanel->GetSize().GetWidth();
    int height = WxPanel->GetSize().GetHeight();

    for (const auto& segment : data)
    {
        Vector4 p1_start, p2_start;
        p1_start.Set(segment.begin.x, segment.begin.y, segment.begin.z);
        p2_start.Set(segment.end.x, segment.end.y, segment.end.z);

        Vector4 p1_trans = M * p1_start;
        Vector4 p2_trans = M * p2_start;

        double w1 = p1_trans.data[3];
        double w2 = p2_trans.data[3];
        if (w1 <= 0.001 || w2 <= 0.001) continue;

        Vector4 p1_proj, p2_proj;
        p1_proj.data[0] = p1_trans.data[0] / w1; // x / w
        p1_proj.data[1] = p1_trans.data[1] / w1; // y / w
        p2_proj.data[0] = p2_trans.data[0] / w2;
        p2_proj.data[1] = p2_trans.data[1] / w2;

        if (!CohenSutherlandLineClip(p1_proj, p2_proj))
        {
            continue; 
        }

        int x1_scr = (int)((p1_proj.data[0] + 1.0) * width / 2.0);
        int y1_scr = (int)((1.0 - p1_proj.data[1]) * height / 2.0);
        int x2_scr = (int)((p2_proj.data[0] + 1.0) * width / 2.0);
        int y2_scr = (int)((1.0 - p2_proj.data[1]) * height / 2.0);

        dcBuffer.SetPen(wxPen(wxColour(segment.color.R, segment.color.G, segment.color.B), 2));
        dcBuffer.DrawLine(x1_scr, y1_scr, x2_scr, y2_scr);
    }
}
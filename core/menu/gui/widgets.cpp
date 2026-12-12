#include "widgets.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <stdio.h>

/* Bodypart names shared across all features. */
static const char* k_bodypart_names[14] = {
    "head", "neck", "spine", "pelvis", "chest", "stomach",
    "left arm", "right arm", "left leg", "right leg",
    "left foot", "right foot", "left hand", "right hand"
};

int gui_bodypart_selector(const char* id, float x, float y, float w,
                          int* selector, int* mask, const char** names, int count)
{
    if (count <= 0 || count > 14)
        count = 14;

    const float btn_h = 18.f;
    const float gap = 6.f;
    const float btn_w = (w - gap * (float)(count + 1)) / (float)count;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);
    ImU32 fill = IM_COL32(58, 66, 51, 255);
    ImU32 gold = IM_COL32(196, 181, 80, 255);

    int hovered = -1;
    ImVec2 mouse = ImGui::GetIO().MousePos;

    for (int i = 0; i < count; ++i) {
        float bx = x + gap + (float)i * (btn_w + gap);
        ImVec2 r0(bx, y);
        ImVec2 r1(bx + btn_w, y + btn_h);

        bool on = (*mask & (1 << i)) != 0;
        bool sel = (*selector == i);

        bool is_hover = mouse.x >= r0.x && mouse.x < r1.x &&
                        mouse.y >= r0.y && mouse.y < r1.y;
        if (is_hover)
            hovered = i;

        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && is_hover) {
            if (!on) {
                *mask = 0;
                *mask |= (1 << i);
                *selector = i;
            } else if (sel && (*mask & ~(1 << i)) == 0) {
                /* deselecting the only selected item - keep it */
            }
        }

        ImU32 hi = on ? dim : lit;
        ImU32 lo = on ? lit : dim;
        dl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), fill);
        dl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), hi);
        dl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), hi);
        dl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, lo);
        dl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, lo);

        if (sel) {
            dl->AddRectFilled(ImVec2(r0.x + 2.f, r0.y + 2.f), ImVec2(r1.x - 2.f, r0.y + 3.f), gold);
            dl->AddRectFilled(ImVec2(r0.x + 2.f, r0.y + 2.f), ImVec2(r0.x + 3.f, r1.y - 2.f), gold);
            dl->AddRectFilled(ImVec2(r0.x + 2.f, r1.y - 3.f), ImVec2(r1.x - 2.f, r1.y - 2.f), dim);
            dl->AddRectFilled(ImVec2(r1.x - 3.f, r0.y + 2.f), ImVec2(r1.x - 2.f, r1.y - 2.f), dim);
        }

        ImFont* font = ImGui::GetFont();
        ImVec2 ts = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.f, names[i]);
        ImU32 tcol = on ? IM_COL32(216, 222, 211, 255) : IM_COL32(117, 128, 111, 255);
        dl->AddText(font, font->FontSize,
                    ImVec2(r0.x + (btn_w - ts.x) * 0.5f, r0.y + (btn_h - ts.y) * 0.5f),
                    tcol, names[i]);
    }

    ImGui::SetCursorScreenPos(ImVec2(x, y + btn_h + gap));
    return hovered >= 0 ? hovered : *selector;
}

/* Playerlist window: port of gui/source btns.cpp */
void gui_playerlist_window(float /*x*/, float /*y*/, bool* opened)
{
    if (!opened || !*opened)
        return;

    static int cur = 0;
    static int picked = -1;
    static float face = 0.f;
    static int body[20];
    static int hp[20];
    static int dist[20];
    static int team[20];
    static int tribe[20];
    static int level[20];
    static int rank[20];
    static int torp[20];
    static int body_ready = 0;
    static int body_step = -1;

    const char* names[] = { "player", "dinos", "world" };
    const int n = 3;
    const char* tribes[] = { "Ty", "Troy", "Tally", "Tyranny", "Try", "Typhoon" };
    const char* ranks[] = { "owner", "admin", "member" };
    static const char xg[9][10] = {
        "##.....##", "###...###", ".###.###.", "..#####..", "...###...",
        "..#####..", ".###.###.", "###...###", "##.....##",
    };

    ImGui::SetNextWindowSize(ImVec2(258.f, 120.f), ImGuiCond_FirstUseEver);
    ImGui::Begin("playerlist", opened,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 a = ImGui::GetWindowPos();
    ImVec2 s = ImGui::GetWindowSize();
    ImVec2 e(a.x + s.x, a.y + s.y);
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);
    ImU32 fill = IM_COL32(76, 88, 68, 255);
    const float bw = 70.f;
    const float bh = 25.f;
    const float gap = 8.f;
    float by = a.y + gap;

    dl->PushClipRect(a, e, false);
    ImFont* ui_font = ImGui::GetFont();
    ImGui::PushFont(ui_font);
    for (int i = 0; i < n; ++i) {
        float bx = a.x + gap + (float)i * (bw + gap);
        ImVec2 r0(bx, by);
        ImVec2 r1(bx + bw, by + bh);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
            ImGui::IsMouseHoveringRect(r0, r1, false))
            cur = i;
        bool on = i == cur;
        ImU32 hi = on ? dim : lit;
        ImU32 lo = on ? lit : dim;
        dl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), fill);
        dl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), hi);
        dl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), hi);
        dl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, lo);
        dl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, lo);
        float tx = bx + 9.f;
        dl->PushClipRect(r0, r1, true);
        ImU32 bcol = on ? IM_COL32(196, 181, 80, 255) : IM_COL32(255, 255, 255, 255);
        dl->AddText(ui_font, ui_font->FontSize, ImVec2(tx + 1.f, by + 6.f), IM_COL32(0, 0, 0, 255), names[i]);
        dl->AddText(ui_font, ui_font->FontSize, ImVec2(tx, by + 5.f), bcol, names[i]);
        dl->PopClipRect();
    }
    ImGui::PopFont();

    float sq = 24.f;
    ImU32 mark = IM_COL32(128, 145, 136, 255);
    for (int k = 0; k < 2; ++k) {
        float x = e.x - gap - sq - k * (sq + gap);
        ImVec2 u(x, by);
        ImVec2 v(x + sq, by + sq);
        dl->AddRectFilled(ImVec2(u.x + 1.f, u.y + 1.f), ImVec2(v.x - 1.f, v.y - 1.f), fill);
        dl->AddRectFilled(u, ImVec2(v.x, u.y + 1.f), lit);
        dl->AddRectFilled(u, ImVec2(u.x + 1.f, v.y), lit);
        dl->AddRectFilled(ImVec2(u.x, v.y - 1.f), v, dim);
        dl->AddRectFilled(ImVec2(v.x - 1.f, u.y), v, dim);
        float ox = u.x + 7.f;
        float oy = u.y + 7.f;
        if (k == 0) {
            for (int gy = 0; gy < 9; ++gy)
                for (int gx = 0; gx < 9; ++gx)
                    if (xg[gy][gx] == '#')
                        dl->AddRectFilled(ImVec2(ox + gx, oy + gy),
                                          ImVec2(ox + gx + 1.f, oy + gy + 1.f), mark);
        } else {
            for (int gy = 7; gy < 9; ++gy)
                for (int gx = 0; gx < 9; ++gx)
                    dl->AddRectFilled(ImVec2(ox + gx, oy + gy),
                                      ImVec2(ox + gx + 1.f, oy + gy + 1.f), mark);
        }
    }
    dl->PopClipRect();

    const float pop_h = 140.f;
    ImVec2 p(a.x + gap, by + bh + gap);
    ImVec2 q(e.x - gap, e.y - gap);
    bool show_pop = picked >= 0 && q.y - pop_h - gap > p.y + 80.f;
    if (show_pop)
        q.y -= pop_h + gap;
    if (q.x <= p.x || q.y <= p.y) {
        ImGui::End();
        return;
    }

    ImGui::SetCursorScreenPos(p);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(62, 70, 55, 255));
    ImGui::BeginChild("pane", ImVec2(q.x - p.x, q.y - p.y), 0,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* cdl = ImGui::GetWindowDrawList();
    ImVec2 c = ImGui::GetWindowPos();
    ImVec2 z = ImGui::GetWindowSize();
    ImVec2 ce(c.x + z.x, c.y + z.y);
    cdl->PushClipRect(c, ce, false);
    cdl->AddRectFilled(c, ImVec2(c.x + 1.f, ce.y), IM_COL32(0, 0, 0, 255));
    cdl->AddRectFilled(ImVec2(c.x, ce.y - 1.f), ce, dim);
    cdl->AddRectFilled(ImVec2(ce.x - 1.f, c.y), ce, lit);
    cdl->AddRectFilled(c, ImVec2(ce.x, c.y + 1.f), IM_COL32(0, 0, 0, 255));

    ImGui::PushFont(ui_font);
    float sec = (float)ImGui::GetTime();
    int step = (int)(sec * 2.5f);
    static float mem_h[512];
    static float cpu_h[512];
    static int ready = 0;
    static int last_step = -1;
    static int ping = 60;
    static int ram = 100;
    static int cpu10 = 10;
    if (!ready) {
        ready = 1;
        srand((unsigned)(sec * 1000.f));
        for (int i = 0; i < 512; ++i) {
            mem_h[i] = (rand() % 101) / 100.f;
            cpu_h[i] = (rand() % 21) / 20.f;
        }
        ping = 60 + rand() % 21;
        ram = 100 + rand() % 101;
        cpu10 = 10 + rand() % 21;
        last_step = step;
    }
    if (step != last_step) {
        int hops = step - last_step;
        if (hops < 1) hops = 1;
        if (hops > 8) hops = 8;
        last_step = step;
        for (int h = 0; h < hops; ++h) {
            for (int i = 0; i < 511; ++i) {
                mem_h[i] = mem_h[i + 1];
                cpu_h[i] = cpu_h[i + 1];
            }
            mem_h[511] = (rand() % 101) / 100.f;
            cpu_h[511] = (rand() % 21) / 20.f;
        }
        ping = 60 + rand() % 21;
        ram = 100 + (int)(mem_h[511] * 100.f + 0.5f);
        cpu10 = 10 + (int)(cpu_h[511] * 20.f + 0.5f);
    }

    char ping_s[32];
    char ram_s[40];
    char cpu_s[40];
    snprintf(ping_s, sizeof(ping_s), "ping - %d", ping);
    snprintf(ram_s, sizeof(ram_s), "ram usage - %d mb", ram);
    snprintf(cpu_s, sizeof(cpu_s), "cpu usage - %d.%d%%", cpu10 / 10, cpu10 % 10);
    const char* parts[] = { "server - EU-RAGNAROK-78162", ping_s, ram_s, cpu_s };
    float mid = c.x + (ce.x - c.x) * 0.5f;
    float x = c.x + 8.f;
    float yy = c.y + 8.f;
    float row = ui_font->FontSize + 4.f;
    cdl->PushClipRect(ImVec2(c.x, c.y), ImVec2(mid, ce.y), true);
    for (int i = 0; i < 4; ++i) {
        cdl->AddText(ui_font, ui_font->FontSize, ImVec2(x + 1.f, yy + 1.f), IM_COL32(0, 0, 0, 255), parts[i]);
        cdl->AddText(ui_font, ui_font->FontSize, ImVec2(x, yy), IM_COL32(255, 255, 255, 255), parts[i]);
        yy += row;
    }
    cdl->PopClipRect();

    float last_top = yy - row;
    ImFontBaked* baked = ui_font->GetFontBaked(ui_font->FontSize);
    float ink_bot = 0.f;
    for (const char* s = parts[3]; *s; ++s) {
        ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*s);
        if (g && g->Y1 > ink_bot)
            ink_bot = g->Y1;
    }
    float line_y = last_top + ink_bot;
    float plot_l = mid + 8.f;
    float plot_t = c.y + 8.f;
    float plot_r = ce.x - 80.f;
    float plot_b = line_y;
    if (plot_r > plot_l + 8.f && plot_b > plot_t + 8.f) {
        int cap = (int)((plot_r - plot_l) / 4.f);
        if (cap > 512) cap = 512;
        if (cap < 1) cap = 1;
        int base = 512 - cap;
        float plot_h = plot_b - plot_t;
        ImU32 gold = IM_COL32(196, 181, 80, 255);
        ImU32 line = IM_COL32(255, 255, 255, 255);
        for (int i = 0; i < cap; ++i) {
            float bx = plot_l + i * 4.f;
            float mem_n = mem_h[base + i];
            cdl->AddRectFilled(ImVec2(bx, plot_b - mem_n * plot_h), ImVec2(bx + 2.f, plot_b), gold);
        }
        ImVec2 prev(0.f, 0.f);
        for (int i = 0; i < cap; ++i) {
            float bx = plot_l + i * 4.f + 1.f;
            float cpu_n = cpu_h[base + i];
            ImVec2 pt(bx, plot_b - cpu_n * plot_h);
            if (i)
                cdl->AddLine(prev, pt, line);
            prev = pt;
        }
        float lx = plot_r + 8.f;
        float ly = plot_t + 4.f;
        cdl->AddRectFilled(ImVec2(lx, ly + 3.f), ImVec2(lx + 8.f, ly + 11.f), gold);
        cdl->AddText(ui_font, ui_font->FontSize, ImVec2(lx + 13.f, ly), IM_COL32(255, 255, 255, 255), "memory");
        ly += row;
        cdl->AddRectFilled(ImVec2(lx, ly + 3.f), ImVec2(lx + 8.f, ly + 11.f), line);
        cdl->AddText(ui_font, ui_font->FontSize, ImVec2(lx + 13.f, ly), IM_COL32(255, 255, 255, 255), "cpu");
    }

    if (cur == 0) {
        float list_top = line_y + 8.f;
        float list_bot = ce.y - 8.f;
        if (list_bot > list_top + 8.f) {
            ImGui::SetCursorScreenPos(ImVec2(c.x + 8.f, list_top));
            ImGui::BeginChild("players", ImVec2(ce.x - c.x - 16.f, list_bot - list_top), 0,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            const int rows = 20;
            float rg = 4.f;
            ImVec2 origin = ImGui::GetCursorScreenPos();
            origin.y += 1.f;
            ImDrawList* ldl = ImGui::GetWindowDrawList();
            ImFont* nick_font = ui_font;
            ImFontBaked* nick_baked = baked;
            if (!body_ready) {
                body_ready = 1;
                for (int n = 0; n < rows; ++n) {
                    body[n] = rand() % 3;
                    hp[n] = 1 + rand() % 100;
                    dist[n] = 10 + rand() % 91;
                    team[n] = rand() % 3;
                    tribe[n] = rand() % 6;
                    level[n] = 1 + rand() % 105;
                    rank[n] = rand() % 3;
                    if (body[n] == 0)
                        torp[n] = 80 + rand() % 21;
                    else if (body[n] == 1)
                        torp[n] = rand() % 40;
                    else
                        torp[n] = 0;
                }
                body_step = step;
            }
            if (step != body_step) {
                body_step = step;
                for (int n = 0; n < rows; ++n) {
                    if (body[n] != 1) continue;
                    dist[n] = 10 + rand() % 91;
                    if (rand() % 2) hp[n] = 1 + rand() % 100;
                }
            }

            // compute row height
            float sq2 = 0.f;
            for (int i = 0; i < rows; ++i) {
                char label[16];
                snprintf(label, sizeof(label), "player %d", i + 1);
                float top = 0.f, bot = 0.f; int got = 0;
                for (const char* ch = label; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = nick_baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!got || g->Y0 < top) top = g->Y0;
                    if (!got || g->Y1 > bot) bot = g->Y1;
                    got = 1;
                }
                char line[32];
                if (body[i] == 0) snprintf(line, sizeof(line), "down");
                else if (body[i] == 1) snprintf(line, sizeof(line), "alive - %d%% HP - %dm", hp[i], dist[i]);
                else snprintf(line, sizeof(line), "dead");
                float st_top = 0.f, st_bot = 0.f; int st_got = 0;
                for (const char* ch = line; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!st_got || g->Y0 < st_top) st_top = g->Y0;
                    if (!st_got || g->Y1 > st_bot) st_bot = g->Y1;
                    st_got = 1;
                }
                const char* tag = "friend";
                if (team[i] == 1) tag = "enemy";
                else if (team[i] == 2) tag = "neutral";
                float tag_top = 0.f, tag_bot = 0.f; int tag_got = 0;
                for (const char* ch = tag; *ch; ++ch) {
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!tag_got || g->Y0 < tag_top) tag_top = g->Y0;
                    if (!tag_got || g->Y1 > tag_bot) tag_bot = g->Y1;
                    tag_got = 1;
                }
                char tribe_s[32];
                snprintf(tribe_s, sizeof(tribe_s), "tribe of %s", tribes[tribe[i]]);
                float tr_top = 0.f, tr_bot = 0.f; int tr_got = 0;
                for (const char* ch = tribe_s; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!tr_got || g->Y0 < tr_top) tr_top = g->Y0;
                    if (!tr_got || g->Y1 > tr_bot) tr_bot = g->Y1;
                    tr_got = 1;
                }
                float side = (bot - top) + (st_bot - st_top) + (tag_bot - tag_top) + (tr_bot - tr_top) + 12.f;
                if (side > sq2) sq2 = side;
            }
            face = sq2;

            for (int i = 0; i < rows; ++i) {
                float ry = origin.y + (float)i * (sq2 + rg);
                float nudge = i == picked ? 2.f : 0.f;
                ImVec2 s0(origin.x, ry);
                ImVec2 s1(origin.x + sq2, ry + sq2);
                ImVec2 a0(s0.x + nudge, s0.y);
                ImVec2 a1(s1.x + nudge, s1.y);

                if (i == picked) {
                    ImVec2 wp = ImGui::GetWindowPos();
                    ImVec2 ws = ImGui::GetWindowSize();
                    ImVec2 r0(a1.x + 2.f, ry - 1.f);
                    ImVec2 r1(wp.x + ws.x - 19.f - 3.f, ry + sq2 + 1.f);
                    ldl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), IM_COL32(58, 66, 51, 255));
                    ldl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), IM_COL32(0, 0, 0, 255));
                    ldl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), IM_COL32(0, 0, 0, 255));
                    ldl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, lit);
                    ldl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, lit);
                }

                // avatar placeholder
                ldl->AddRectFilled(ImVec2(a0.x + 1.f, a0.y + 1.f), ImVec2(a1.x - 1.f, a1.y - 1.f), IM_COL32(58, 66, 51, 255));
                ldl->AddRectFilled(a0, ImVec2(a1.x, a0.y + 1.f), lit);
                ldl->AddRectFilled(a0, ImVec2(a0.x + 1.f, a1.y), lit);
                ldl->AddRectFilled(ImVec2(a0.x, a1.y - 1.f), a1, dim);
                ldl->AddRectFilled(ImVec2(a1.x - 1.f, a0.y), a1, dim);

                ImGuiWindow* aw = ImGui::GetCurrentWindow();
                ImVec2 keep = aw->DC.CursorMaxPos;
                ImGui::SetCursorScreenPos(a0);
                ImGui::PushID(i);
                ImGui::InvisibleButton("av", ImVec2(a1.x - a0.x, a1.y - a0.y));
                ImGui::PopID();
                aw->DC.CursorMaxPos = keep;
                if (ImGui::IsItemClicked())
                    picked = i;

                char label[16];
                snprintf(label, sizeof(label), "player %d", i + 1);
                float top = 0.f, bot = 0.f; int got = 0;
                for (const char* ch = label; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = nick_baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!got || g->Y0 < top) top = g->Y0;
                    if (!got || g->Y1 > bot) bot = g->Y1;
                    got = 1;
                }
                float ty = ry - top;
                float tx2 = s1.x + nudge;
                ldl->AddText(nick_font, nick_font->FontSize, ImVec2(tx2 + 9.f, ty + 1.f), IM_COL32(0, 0, 0, 255), label);
                ldl->AddText(nick_font, nick_font->FontSize, ImVec2(tx2 + 8.f, ty), IM_COL32(255, 255, 255, 255), label);

                char line[32];
                ImU32 st_col = IM_COL32(255, 140, 0, 255);
                if (body[i] == 0)
                    snprintf(line, sizeof(line), "down");
                else if (body[i] == 1) {
                    snprintf(line, sizeof(line), "alive - %d%% HP - %dm", hp[i], dist[i]);
                    st_col = IM_COL32(0, 255, 0, 255);
                } else {
                    snprintf(line, sizeof(line), "dead");
                    st_col = IM_COL32(255, 0, 0, 255);
                }
                float st_top2 = 0.f, st_bot2 = 0.f; int st_got2 = 0;
                for (const char* ch = line; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!st_got2 || g->Y0 < st_top2) st_top2 = g->Y0;
                    if (!st_got2 || g->Y1 > st_bot2) st_bot2 = g->Y1;
                    st_got2 = 1;
                }
                float sy = ty + bot + 3.f - st_top2;
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 9.f, sy + 1.f), IM_COL32(0, 0, 0, 255), line);
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 8.f, sy), st_col, line);

                const char* tag = "friend";
                if (team[i] == 1) tag = "enemy";
                else if (team[i] == 2) tag = "neutral";
                float tag_top2 = 0.f, tag_bot2 = 0.f; int tag_got2 = 0;
                for (const char* ch = tag; *ch; ++ch) {
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!tag_got2 || g->Y0 < tag_top2) tag_top2 = g->Y0;
                    if (!tag_got2 || g->Y1 > tag_bot2) tag_bot2 = g->Y1;
                    tag_got2 = 1;
                }
                float tag_y = sy + st_bot2 + 3.f - tag_top2;
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 9.f, tag_y + 1.f), IM_COL32(0, 0, 0, 255), tag);
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 8.f, tag_y), IM_COL32(255, 255, 255, 255), tag);

                char tribe_s2[32];
                snprintf(tribe_s2, sizeof(tribe_s2), "tribe of %s", tribes[tribe[i]]);
                float tr_top2 = 0.f; int tr_got2 = 0;
                for (const char* ch = tribe_s2; *ch; ++ch) {
                    if (*ch == ' ') continue;
                    ImFontGlyph* g = baked->FindGlyph((ImWchar)(unsigned char)*ch);
                    if (!g) continue;
                    if (!tr_got2 || g->Y0 < tr_top2) tr_top2 = g->Y0;
                    tr_got2 = 1;
                }
                float tr_y = tag_y + tag_bot2 + 3.f - tr_top2;
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 9.f, tr_y + 1.f), IM_COL32(0, 0, 0, 255), tribe_s2);
                ldl->AddText(ui_font, ui_font->FontSize, ImVec2(tx2 + 8.f, tr_y), IM_COL32(255, 255, 255, 255), tribe_s2);
            }
            ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + (rows - 1) * (sq2 + rg) + sq2));
            ImGui::Dummy(ImVec2(1.f, 1.f));
            ImGui::EndChild();
        }
    }
    ImGui::PopFont();
    cdl->PopClipRect();
    ImGui::EndChild();
    ImGui::PopStyleColor();

    if (show_pop) {
        ImVec2 pp(p.x, q.y + gap);
        ImGui::SetCursorScreenPos(pp);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(62, 70, 55, 255));
        ImGui::BeginChild("card", ImVec2(q.x - p.x, pop_h), 0,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImDrawList* pdl = ImGui::GetWindowDrawList();
        ImVec2 c0 = ImGui::GetWindowPos();
        ImVec2 c1(c0.x + (q.x - p.x), c0.y + pop_h);
        pdl->PushClipRect(c0, c1, false);
        pdl->AddRectFilled(c0, ImVec2(c0.x + 1.f, c1.y), IM_COL32(0, 0, 0, 255));
        pdl->AddRectFilled(ImVec2(c0.x, c1.y - 1.f), c1, dim);
        pdl->AddRectFilled(ImVec2(c1.x - 1.f, c0.y), c1, lit);
        pdl->AddRectFilled(c0, ImVec2(c1.x, c0.y + 1.f), IM_COL32(0, 0, 0, 255));

        float side = pop_h - gap * 2.f;
        ImVec2 f0(c0.x + gap, c0.y + gap);
        ImVec2 f1(f0.x + side, f0.y + side);
        pdl->AddRectFilled(ImVec2(f0.x + 1.f, f0.y + 1.f), ImVec2(f1.x - 1.f, f1.y - 1.f), IM_COL32(58, 66, 51, 255));
        pdl->AddRectFilled(f0, ImVec2(f1.x, f0.y + 1.f), lit);
        pdl->AddRectFilled(f0, ImVec2(f0.x + 1.f, f1.y), lit);
        pdl->AddRectFilled(ImVec2(f0.x, f1.y - 1.f), f1, dim);
        pdl->AddRectFilled(ImVec2(f1.x - 1.f, f0.y), f1, dim);

        float by0 = f1.y - bh;
        if (body_ready && face > 1.f && picked >= 0 && picked < 20) {
            float k = 1.f;
            float nx = f1.x + 8.f * k;
            float ns = ui_font->FontSize * k;
            float us = ui_font->FontSize * k;
            ImFontBaked* nb = baked;
            ImFontBaked* ub = baked;
            char label[32];
            snprintf(label, sizeof(label), "player %d - lvl %d", picked + 1, level[picked]);
            float top = 0.f, bot = 0.f; int got = 0;
            for (const char* ch = label; *ch; ++ch) {
                if (*ch == ' ') continue;
                ImFontGlyph* g = nb->FindGlyph((ImWchar)(unsigned char)*ch);
                if (!g) continue;
                if (!got || g->Y0 < top) top = g->Y0;
                if (!got || g->Y1 > bot) bot = g->Y1;
                got = 1;
            }
            char line[64];
            ImU32 st_col = IM_COL32(255, 140, 0, 255);
            const char* st = "knocked";
            if (body[picked] == 1) { st = "alive"; st_col = IM_COL32(0, 255, 0, 255); }
            else if (body[picked] == 2) { st = "dead"; st_col = IM_COL32(255, 0, 0, 255); }
            snprintf(line, sizeof(line), "%s - %d%% HP - %d%% torp - %dm", st, hp[picked], torp[picked], dist[picked]);
            float st_top = 0.f, st_bot = 0.f; int st_got = 0;
            for (const char* ch = line; *ch; ++ch) {
                if (*ch == ' ') continue;
                ImFontGlyph* g = ub->FindGlyph((ImWchar)(unsigned char)*ch);
                if (!g) continue;
                if (!st_got || g->Y0 < st_top) st_top = g->Y0;
                if (!st_got || g->Y1 > st_bot) st_bot = g->Y1;
                st_got = 1;
            }
            char tribe_s[40];
            snprintf(tribe_s, sizeof(tribe_s), "tribe of %s - %s", tribes[tribe[picked]], ranks[rank[picked]]);
            float tr_top = 0.f; int tr_got = 0;
            for (const char* ch = tribe_s; *ch; ++ch) {
                if (*ch == ' ') continue;
                ImFontGlyph* g = ub->FindGlyph((ImWchar)(unsigned char)*ch);
                if (!g) continue;
                if (!tr_got || g->Y0 < tr_top) tr_top = g->Y0;
                tr_got = 1;
            }
            float ty = f0.y - top * k;
            float sy = ty + (bot + 3.f - st_top) * k;
            float tr_y = sy + (st_bot + 3.f - tr_top) * k;
            pdl->AddText(ui_font, ns, ImVec2(nx + k - 1.f, ty + k), IM_COL32(0, 0, 0, 255), label);
            pdl->AddText(ui_font, ns, ImVec2(nx - 1.f, ty), IM_COL32(255, 255, 255, 255), label);
            pdl->AddText(ui_font, us, ImVec2(nx + k, sy + k), IM_COL32(0, 0, 0, 255), line);
            pdl->AddText(ui_font, us, ImVec2(nx, sy), st_col, line);
            pdl->AddText(ui_font, us, ImVec2(nx + k, tr_y + k), IM_COL32(0, 0, 0, 255), tribe_s);
            pdl->AddText(ui_font, us, ImVec2(nx, tr_y), IM_COL32(255, 255, 255, 255), tribe_s);
        }

        float bx0 = f1.x + gap;
        for (int n = 0; n < 4; ++n) {
            float x = bx0 + (float)n * (bw + gap);
            ImVec2 r0(x, by0);
            ImVec2 r1(x + bw, by0 + bh);
            pdl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), fill);
            pdl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), lit);
            pdl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), lit);
            pdl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, dim);
            pdl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, dim);
        }

        ImVec2 u(c1.x - gap - sq, c0.y + gap);
        ImVec2 v(u.x + sq, u.y + sq);
        ImGuiWindow* cw = ImGui::GetCurrentWindow();
        ImVec2 keep2 = cw->DC.CursorMaxPos;
        ImGui::SetCursorScreenPos(u);
        ImGui::InvisibleButton("cardx", ImVec2(sq, sq));
        cw->DC.CursorMaxPos = keep2;
        if (ImGui::IsItemClicked())
            picked = -1;
        bool down = ImGui::IsItemActive();
        ImU32 hi = down ? dim : lit;
        ImU32 lo = down ? lit : dim;
        pdl->AddRectFilled(ImVec2(u.x + 1.f, u.y + 1.f), ImVec2(v.x - 1.f, v.y - 1.f), fill);
        pdl->AddRectFilled(u, ImVec2(v.x, u.y + 1.f), hi);
        pdl->AddRectFilled(u, ImVec2(u.x + 1.f, v.y), hi);
        pdl->AddRectFilled(ImVec2(u.x, v.y - 1.f), v, lo);
        pdl->AddRectFilled(ImVec2(v.x - 1.f, u.y), v, lo);
        float ox = u.x + 7.f;
        float oy = u.y + 7.f;
        for (int gy = 0; gy < 9; ++gy)
            for (int gx = 0; gx < 9; ++gx)
                if (xg[gy][gx] == '#')
                    pdl->AddRectFilled(ImVec2(ox + gx, oy + gy),
                                       ImVec2(ox + gx + 1.f, oy + gy + 1.f), mark);
        pdl->PopClipRect();
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }

    static int extra = 0;
    float add = pop_h + gap;
    int want = picked >= 0 ? 1 : 0;
    if (want != extra) {
        float nh = s.y + (want ? add : -add);
        ImVec2 pos = ImGui::GetWindowPos();
        float ny = pos.y;
        if (want) {
            float disp_y = ImGui::GetIO().DisplaySize.y;
            if (ny + nh > disp_y) ny = disp_y - nh;
            if (ny < 0.f) ny = 0.f;
        }
        ImGui::SetWindowPos(ImVec2(pos.x, ny));
        ImGui::SetWindowSize(ImVec2(s.x, nh));
        extra = want;
    }

    ImGui::End();
}

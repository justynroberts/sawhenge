#include "PluginEditor.h"
#include "BinaryData.h"

using namespace sawhenge;

namespace {
constexpr int kW = 1120, kH = 760, kRowH = 22;
// Tabler Icons (MIT), outline set
const char* kChevronLeft = "M15 6l-6 6l6 6";
const char* kChevronRight = "M9 6l6 6l-6 6";
const char* kSelector = "M8 9l4 -4l4 4 M16 15l-4 4l-4 -4";

juce::Path tabler(const char* d)
{
    juce::Path out;
    juce::StringArray parts; parts.addTokens(juce::String(d), "M", "");
    for (auto& s : parts) if (s.trim().isNotEmpty()) out.addPath(juce::Drawable::parseSVGPath("M" + s));
    return out;
}
void strokeIcon(juce::Graphics& g, const juce::Path& icon, juce::Rectangle<float> box, juce::Colour c)
{
    const float sc = box.getWidth() / 24.0f;
    g.setColour(c);
    g.strokePath(icon, juce::PathStrokeType(1.75f * sc * (24.0f / 16.0f) * 0.62f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                 juce::AffineTransform::scale(sc).translated(box.getX(), box.getY()));
}
}

Theme Theme::make(bool dark)
{
    Theme t; t.dark = dark;
    if (dark) {
        t.bg = juce::Colour(0xff20262b); t.raise = juce::Colour(0xff283037); t.text = juce::Colour(0xffe9e4d8);
        t.muted = juce::Colour(0xff9aa6ac); t.line = juce::Colour(0xff3b464e); t.accent = juce::Colour(0xffff7a3a);
        t.stone = juce::Colour(0xff4d5459); t.sky = juce::Colour(0xff252c32);
    } else {
        t.bg = juce::Colour(0xffe4e7e5); t.raise = juce::Colour(0xffd8dcda); t.text = juce::Colour(0xff1a2024);
        t.muted = juce::Colour(0xff515d64); t.line = juce::Colour(0xffb7bfbf); t.accent = juce::Colour(0xffc2410c);
        t.stone = juce::Colour(0xff2b3338); t.sky = juce::Colour(0xffecefed);
    }
    return t;
}

Fonts::Fonts()
{
    text = juce::Typeface::createSystemTypefaceFor(BinaryData::ArchivoText_ttf, BinaryData::ArchivoText_ttfSize);
    strong = juce::Typeface::createSystemTypefaceFor(BinaryData::ArchivoStrong_ttf, BinaryData::ArchivoStrong_ttfSize);
    hero = juce::Typeface::createSystemTypefaceFor(BinaryData::ArchivoHero_ttf, BinaryData::ArchivoHero_ttfSize);
}

// ====================================================================== Row
Row::Row(SawhengeEditor& e, int paramIndex)
    : ed(e), p(paramIndex), param(*e.proc.param(paramIndex)),
      att(param, [this](float v) { value = v; repaint(); }, nullptr)
{
    choice = def(p).kind == kChoice;
    setWantsKeyboardFocus(true);
    setTitle(sawhengeHostName(p));
    setMouseCursor(choice ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
    att.sendInitialUpdate();
}

void Row::paint(juce::Graphics& g)
{
    const auto& t = ed.theme;
    const bool hot = isMouseOver() || dragging || hasKeyboardFocus(false);
    const auto r = getLocalBounds().toFloat();
    const float trackY = r.getBottom() - 3.0f;
    g.setFont(ed.fonts.t(13.0f));
    g.setColour(hot ? t.text : t.muted);
    g.drawText(def(p).name, r.withTrimmedBottom(4.0f), juce::Justification::centredLeft, false);
    g.setColour(t.text);
    auto valueArea = r.withTrimmedBottom(4.0f);
    if (choice) {
        strokeIcon(g, tabler(kSelector), { r.getRight() - 13.0f, 3.0f, 13.0f, 13.0f }, hot ? t.accent : t.muted);
        valueArea.removeFromRight(16.0f);
    }
    g.drawText(sawhengeFormat(p, value), valueArea, juce::Justification::centredRight, false);

    g.setColour(t.line);
    g.fillRect(r.getX(), trackY, r.getWidth(), 1.0f);
    if (!choice) {
        const float n = param.convertTo0to1(value);
        const bool bipolar = def(p).lo < 0;
        const float x0 = bipolar ? r.getX() + r.getWidth() * param.convertTo0to1(0.0f) : r.getX();
        const float x1 = r.getX() + r.getWidth() * n;
        g.setColour(hot ? t.accent : t.text);
        g.fillRect(juce::jmin(x0, x1), trackY - 1.0f, std::abs(x1 - x0), 2.0f);
        g.fillRect(x1 - 0.5f, trackY - 4.0f, 1.5f, 6.0f);
    }
    if (hasKeyboardFocus(false)) {
        g.setColour(t.accent);
        g.drawRect(r.expanded(0.0f).withTrimmedBottom(-1.0f), 1.0f);
    }
}

void Row::showMenu()
{
    juce::StringArray c; c.addTokens(def(p).choices, "|", "");
    juce::PopupMenu m;
    for (int i = 0; i < c.size(); ++i) m.addItem(i + 1, c[i], true, juce::roundToInt(value) == i);
    juce::Component::SafePointer<Row> safe(this);
    m.showMenuAsync(ed.menuOptions(*this), [safe](int r) {
        if (safe != nullptr && r > 0) safe->att.setValueAsCompleteGesture((float) (r - 1));
    });
}

void Row::nudge(float deltaNorm)
{
    const float n = juce::jlimit(0.0f, 1.0f, param.convertTo0to1(value) + deltaNorm);
    att.setValueAsCompleteGesture(param.convertFrom0to1(n));
}

void Row::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (choice) { showMenu(); return; }
    if (e.mods.isPopupMenu()) return;
    dragStart = param.convertTo0to1(value);
    dragging = true;
    att.beginGesture();
}

void Row::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging) return;
    const float scale = e.mods.isShiftDown() ? 0.1f : 1.0f;
    const float d = ((float) e.getDistanceFromDragStartX() - (float) e.getDistanceFromDragStartY() * 0.5f) / juce::jmax(120.0f, (float) getWidth());
    att.setValueAsPartOfGesture(param.convertFrom0to1(juce::jlimit(0.0f, 1.0f, dragStart + d * scale)));
}

void Row::mouseUp(const juce::MouseEvent&)
{
    if (dragging) { dragging = false; att.endGesture(); repaint(); }
}

void Row::mouseDoubleClick(const juce::MouseEvent&)
{
    if (!choice) att.setValueAsCompleteGesture(param.convertFrom0to1(param.getDefaultValue()));
}

void Row::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (choice) { juce::Component::mouseWheelMove(e, w); return; }
    nudge(w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.12f));
}

bool Row::keyPressed(const juce::KeyPress& k)
{
    if (choice) {
        if (k == juce::KeyPress::returnKey || k == juce::KeyPress::spaceKey) { showMenu(); return true; }
        const int n = juce::StringArray::fromTokens(def(p).choices, "|", "").size();
        if (k == juce::KeyPress::leftKey || k == juce::KeyPress::downKey) { att.setValueAsCompleteGesture((float) juce::jmax(0, juce::roundToInt(value) - 1)); return true; }
        if (k == juce::KeyPress::rightKey || k == juce::KeyPress::upKey) { att.setValueAsCompleteGesture((float) juce::jmin(n - 1, juce::roundToInt(value) + 1)); return true; }
        return false;
    }
    const float step = k.getModifiers().isShiftDown() ? 0.002f : 0.02f;
    if (k.isKeyCode(juce::KeyPress::leftKey) || k.isKeyCode(juce::KeyPress::downKey)) { nudge(-step); return true; }
    if (k.isKeyCode(juce::KeyPress::rightKey) || k.isKeyCode(juce::KeyPress::upKey)) { nudge(step); return true; }
    return false;
}

// ====================================================================== buttons
IconButton::IconButton(SawhengeEditor& e, const juce::String& name, const char* svgPath) : juce::Button(name), ed(e), icon(tabler(svgPath))
{
    setTitle(name);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus(true);
}
void IconButton::paintButton(juce::Graphics& g, bool over, bool down)
{
    const auto& t = ed.theme;
    auto r = getLocalBounds().toFloat();
    if (over || down) { g.setColour(t.raise); g.fillRoundedRectangle(r, 2.0f); }
    strokeIcon(g, icon, r.withSizeKeepingCentre(18.0f, 18.0f), down ? t.accent : (over ? t.text : t.muted));
    if (hasKeyboardFocus(false)) { g.setColour(t.accent); g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.5f); }
}

TextLink::TextLink(SawhengeEditor& e, const juce::String& text) : juce::Button(text), ed(e)
{
    setTitle(text);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus(true);
}
void TextLink::paintButton(juce::Graphics& g, bool over, bool)
{
    const auto& t = ed.theme;
    auto r = getLocalBounds().toFloat();
    g.setFont(strongFace ? ed.fonts.s(15.0f) : ed.fonts.t(13.0f));
    g.setColour(current || over || strongFace ? t.text : t.muted);
    g.drawText(getButtonText(), r, strongFace ? juce::Justification::centredLeft : juce::Justification::centred, true);
    if (current) { g.setColour(t.accent); g.fillRect(r.getX() + 4.0f, r.getBottom() - 6.0f, r.getWidth() - 8.0f, 2.0f); }
    if (hasKeyboardFocus(false)) { g.setColour(t.accent); g.drawRect(r.reduced(0.5f), 1.5f); }
}

// ====================================================================== henge
void HengeView::paint(juce::Graphics& g)
{
    const auto& t = ed.theme;
    const auto& tab = ed.table;
    const float w = (float) getWidth(), h = (float) getHeight();
    const float ground = h - 30.0f;
    const float cx = std::floor(w * 0.44f), cy = ground - 24.0f, R = juce::jmin(126.0f, ground - 30.0f);
    const float detune = ed.proc.value(pDetune);
    const float cents = 120.0f * detune * detune;

    g.setColour(t.sky);
    g.fillRect(0.0f, 0.0f, w, ground);

    // ---- the blade
    {
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(0, 0, getWidth(), (int) ground);
        const float hub = R * 0.56f;
        const float spin = (float) time * 0.04f;
        float level = 0;
        if (ed.sounding > 0) { for (int i = 0; i < SawhengeProcessor::kScope; i += 4) level += ed.scope[i] * ed.scope[i]; level = std::sqrt(level / (float) (SawhengeProcessor::kScope / 4)); }
        const float swell = 0.9f + juce::jmin(0.25f, level * 0.9f);
        auto ring = [&](int start, int count, float r0, float span, float alpha, juce::Colour col, float layerSpin) {
            if (count <= 0) return;
            juce::Path teeth;
            const float shear = cents * 0.006f;
            const int stride = juce::jmax(1, count / 384); // enough teeth to read as a blade
            for (int j = 0; j < count; j += stride) {
                const int i = start + j;
                const float wgt = juce::jmin(1.0f, tab.gL[i] + tab.gR[i] > 0 ? tab.weight[i] : 0.0f);
                const float a = juce::MathConstants<float>::twoPi * ((float) j / (float) count) + spin * layerSpin + (float) time * tab.pos[i] * shear;
                const float len = span * (0.25f + 0.75f * wgt) * swell;
                const float ca = std::cos(a), sa = std::sin(a);
                teeth.startNewSubPath(cx + ca * r0, cy + sa * r0);
                teeth.lineTo(cx + ca * (r0 + len), cy + sa * (r0 + len));
            }
            g.setColour(col.withAlpha(alpha));
            g.strokePath(teeth, juce::PathStrokeType(count > 200 ? 1.0f : (count > 60 ? 1.2f : 1.6f)));
        };
        const float density = tab.nMain > 500 ? 0.55f : (tab.nMain > 100 ? 0.75f : 1.0f);
        ring(0, tab.nMain, hub + 2.0f, R * 0.40f, density, t.accent, 1.0f);
        ring(tab.nMain, tab.nLow, hub - 18.0f, 14.0f, 0.8f, t.muted, -0.6f);
        ring(tab.nMain + tab.nLow, tab.nHigh, R * 1.0f + 6.0f, 12.0f, 0.8f, t.muted, 1.7f);
        g.setColour(t.accent);
        g.drawEllipse(cx - hub, cy - hub, hub * 2.0f, hub * 2.0f, 1.2f);
        g.drawEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 1.2f);
    }

    // ---- the stones: x offset from centre, width, height, lintel to the next stone
    struct Stone { float x, w, h; bool lintel; };
    static const Stone stones[] = {
        { -338, 58, 13, false }, { -262, 22, 60, false }, { -222, 27, 66, true }, { -168, 25, 64, false },
        { -116, 26, 70, true }, { -66, 26, 68, false }, { -44, 31, 112, true }, { 15, 31, 110, false },
        { 76, 26, 70, true }, { 122, 25, 66, false }, { 176, 24, 62, false }, { 226, 27, 54, false }, { 286, 50, 12, false },
    };
    const int nStones = (int) (sizeof(stones) / sizeof(stones[0]));
    auto jit = [](int i, int k) { return (hash01((uint32_t) (i * 31 + k * 7 + 11)) - 0.5f); };
    g.setColour(t.stone);
    for (int i = 0; i < nStones; ++i) {
        const auto& s = stones[i];
        const float x = cx + s.x, top = ground - s.h;
        juce::Path q;
        q.startNewSubPath(x + jit(i, 0) * 4.0f, ground);
        q.lineTo(x + 2.0f + jit(i, 1) * 5.0f, top + jit(i, 2) * 5.0f);
        q.lineTo(x + s.w - 2.0f + jit(i, 3) * 5.0f, top + jit(i, 4) * 5.0f);
        q.lineTo(x + s.w + jit(i, 5) * 4.0f, ground);
        q.closeSubPath();
        g.fillPath(q);
        if (s.lintel && i + 1 < nStones) {
            const auto& n = stones[i + 1];
            const float lt = ground - juce::jmax(s.h, n.h) - 13.0f;
            juce::Path l;
            l.startNewSubPath(x - 5.0f, lt + 13.0f + jit(i, 6) * 2.0f);
            l.lineTo(x - 3.0f, lt + jit(i, 7) * 3.0f);
            l.lineTo(cx + n.x + n.w + 4.0f, lt + jit(i, 8) * 3.0f);
            l.lineTo(cx + n.x + n.w + 6.0f, lt + 13.0f + jit(i, 9) * 2.0f);
            l.closeSubPath();
            g.fillPath(l);
        }
    }
    g.fillRect(0.0f, ground - 1.0f, w, 2.0f);

    // ---- under the ground: every saw on a cents rule. The animation only redraws what is above it.
    if ((float) g.getClipBounds().getBottom() <= ground + 1.0f) return;
    const float half = juce::jmin(cx - 8.0f, w - cx - 8.0f, 330.0f);
    const float pxPerCent = half / 125.0f;
    g.setFont(ed.fonts.t(11.0f));
    for (int c = -100; c <= 100; c += 50) {
        const float x = cx + (float) c * pxPerCent;
        g.setColour(t.line);
        g.fillRect(x, ground + 1.0f, 1.0f, 24.0f);
        g.setColour(t.muted);
        g.drawText((c > 0 ? "+" : "") + juce::String(c) + (c == 100 ? " ct" : ""), juce::Rectangle<float>(x + 4.0f, ground + 14.0f, 50.0f, 12.0f), juce::Justification::centredLeft, false);
    }
    juce::Path rule;
    for (int i = 0; i < tab.nMain; ++i) {
        const float x = cx + tab.pos[i] * cents * pxPerCent;
        rule.startNewSubPath(x, ground + 2.0f);
        rule.lineTo(x, ground + 4.0f + 9.0f * juce::jmin(1.0f, tab.weight[i]));
    }
    g.setColour(t.accent.withAlpha(tab.nMain > 300 ? 0.6f : 0.95f));
    g.strokePath(rule, juce::PathStrokeType(1.0f));
}

// ====================================================================== filter curve
void CurveView::refresh()
{
    const float k[4] = { ed.proc.value(base), ed.proc.value(base + 1), ed.proc.value(base + 2), ed.proc.value(base + 4) };
    bool same = !db.empty();
    for (int i = 0; i < 4; ++i) if (std::abs(k[i] - key[i]) > 1e-5f) same = false;
    if (same) return;
    for (int i = 0; i < 4; ++i) key[i] = k[i];
    const int type = juce::roundToInt(k[0]);
    const int points = 110, len = 4096;
    db.assign((size_t) points, -60.0f);
    if (type != fOff) {
        Filter f; f.prepare(48000.0f); f.set(type, k[1], k[2], 0.0f, k[3]);
        std::vector<float> ir((size_t) len);
        for (int n = 0; n < len; ++n) {
            const float fade = n > len * 3 / 4 ? 0.5f + 0.5f * std::cos(juce::MathConstants<float>::pi * (float) (n - len * 3 / 4) / (float) (len / 4)) : 1.0f;
            ir[(size_t) n] = f.tick(n == 0 ? 0.01f : 0.0f, 0) * 100.0f * fade;
        }
        for (int i = 0; i < points; ++i) {
            const double freq = 20.0 * std::pow(1000.0, (double) i / (double) (points - 1));
            const double wv = 2.0 * juce::MathConstants<double>::pi * freq / 48000.0;
            double re = 0, im = 0;
            const double cw = std::cos(wv), sw = std::sin(wv);
            double c = 1, s = 0;
            for (int n = 0; n < len; ++n) { re += ir[(size_t) n] * c; im -= ir[(size_t) n] * s; const double c2 = c * cw - s * sw; s = s * cw + c * sw; c = c2; }
            db[(size_t) i] = (float) (10.0 * std::log10(re * re + im * im + 1e-9));
        }
    }
    repaint();
}

void CurveView::paint(juce::Graphics& g)
{
    const auto& t = ed.theme;
    const auto r = getLocalBounds().toFloat();
    const int type = juce::roundToInt(key[0]);
    static const char* hint[] = { "Bypassed", "Morph runs LP24, LP12, band, HP24", "Morph runs low, band, high, notch", "Morph runs low, band, high. Overdriven resonance",
                                  "Tuned comb. Morph damps it", "Morph runs A E I O U. Cutoff shifts the formants" };
    g.setColour(t.line);
    for (double f : { 100.0, 1000.0, 10000.0 }) {
        const float x = r.getX() + r.getWidth() * (float) (std::log(f / 20.0) / std::log(1000.0));
        g.fillRect(x, r.getY(), 1.0f, r.getHeight());
    }
    g.fillRect(r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
    auto yOf = [&](float d) { return juce::jmap(juce::jlimit(-42.0f, 24.0f, d), 24.0f, -42.0f, r.getY() + 2.0f, r.getBottom() - 2.0f); };
    g.setColour(t.line);
    g.fillRect(r.getX(), yOf(0.0f), r.getWidth(), 1.0f);
    if (type != fOff && !db.empty()) {
        juce::Path pth;
        for (size_t i = 0; i < db.size(); ++i) {
            const float x = r.getX() + r.getWidth() * (float) i / (float) (db.size() - 1);
            if (i == 0) pth.startNewSubPath(x, yOf(db[i])); else pth.lineTo(x, yOf(db[i]));
        }
        g.setColour(t.text);
        g.strokePath(pth, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved));
        const float cx = r.getX() + r.getWidth() * (float) (std::log(juce::jlimit(20.0f, 20000.0f, key[1]) / 20.0f) / std::log(1000.0));
        g.setColour(t.accent);
        g.fillRect(cx, r.getY(), 1.5f, r.getHeight());
    }
    g.setFont(ed.fonts.t(11.0f));
    g.setColour(t.muted);
    g.drawText(hint[juce::jlimit(0, 5, type)], r.reduced(6.0f, 3.0f), juce::Justification::topLeft, false);
}

// ====================================================================== editor
SawhengeEditor::SawhengeEditor(SawhengeProcessor& pr)
    : juce::AudioProcessorEditor(pr), proc(pr), content(*this), henge(*this), curve1(*this, pF1Type), curve2(*this, pF2Type),
      prev(*this, "Previous patch", kChevronLeft), next(*this, "Next patch", kChevronRight),
      patchButton(*this, "Patch"), saveB(*this, "Save"), loadB(*this, "Load"), lightB(*this, "Light"), darkB(*this, "Dark"), autoB(*this, "Auto")
{
    addAndMakeVisible(content);
    patchButton.strongFace = true;
    build();
    applyTheme();
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double) kW / (double) kH);
    setResizeLimits(840, 570, 1680, 1140);
    setSize(kW, kH);
    timerCallback();
    startTimerHz(30);
}

SawhengeEditor::~SawhengeEditor() { stopTimer(); }

void SawhengeEditor::column(int x, int w, int& y, const juce::String& title, std::initializer_list<int> params)
{
    headings.push_back({ title, x, y, w });
    y += 26;
    for (int p : params) {
        auto* r = rows.add(new Row(*this, p));
        content.addAndMakeVisible(r);
        r->setBounds(x, y, w, kRowH);
        y += kRowH;
    }
    y += 14;
}

void SawhengeEditor::build()
{
    content.addAndMakeVisible(henge);
    content.addAndMakeVisible(curve1);
    content.addAndMakeVisible(curve2);
    for (auto* b : { (juce::Button*) &prev, (juce::Button*) &next, (juce::Button*) &patchButton, (juce::Button*) &saveB, (juce::Button*) &loadB, (juce::Button*) &lightB, (juce::Button*) &darkB, (juce::Button*) &autoB })
        content.addAndMakeVisible(b);

    prev.setBounds(232, 12, 26, 26);
    next.setBounds(258, 12, 26, 26);
    patchButton.setBounds(292, 10, 300, 30);
    saveB.setBounds(608, 10, 52, 30);
    loadB.setBounds(660, 10, 52, 30);
    saveB.onClick = [this] { savePatchAs(); };
    loadB.onClick = [this] { loadPatchFile(); };
    saveB.setTitle("Save patch");
    loadB.setTitle("Load patch");
    lightB.setBounds(kW - 24 - 156, 10, 52, 30);
    darkB.setBounds(kW - 24 - 104, 10, 52, 30);
    autoB.setBounds(kW - 24 - 52, 10, 52, 30);
    prev.onClick = [this] { stepPatch(-1); };
    next.onClick = [this] { stepPatch(1); };
    patchButton.onClick = [this] { showPatchMenu(); };
    lightB.onClick = [this] { setThemeChoice("light"); };
    darkB.onClick = [this] { setThemeChoice("dark"); };
    autoB.onClick = [this] { setThemeChoice("auto"); };

    henge.setBounds(232, 56, kW - 232 - 24, 188);

    const int top = 264;
    int y = top;
    column(24, 184, y, "Saw", { pCount, pDetune, pShape, pFocus, pWidth, pPhase, pDrift, pAir });
    column(24, 184, y, "Layers", { pLow, pHigh, pSub, pNoise });
    column(24, 184, y, "Effects", { pHyper, pHyperDet, pComp });

    // filters: curve, then eight controls in two columns
    auto filterBlock = [&](int x, int yy, const juce::String& title, int base, CurveView& curve) {
        headings.push_back({ title, x, yy, 384 });
        curve.setBounds(x, yy + 26, 384, 84);
        for (int i = 0; i < 8; ++i) {
            auto* r = rows.add(new Row(*this, base + i));
            content.addAndMakeVisible(r);
            r->setBounds(x + (i / 4) * 200, yy + 118 + (i % 4) * kRowH, 184, kRowH);
        }
    };
    filterBlock(232, top, "Filter 1", pF1Type, curve1);
    filterBlock(232, top + 222, "Filter 2", pF2Type, curve2);
    {
        auto* r = rows.add(new Row(*this, pRoute));
        content.addAndMakeVisible(r);
        r->setBounds(232, top + 222 + 118 + 4 * kRowH + 10, 384, kRowH);
    }

    y = top;
    column(648, 200, y, "Amp envelope", { pAmpA, pAmpD, pAmpS, pAmpR });
    column(648, 200, y, "Filter envelope", { pFltA, pFltD, pFltS, pFltR });
    column(648, 200, y, "Touch", { pVelAmp, pVelCut, pWheelCut });
    column(648, 200, y, "Motion", { pLfoRate, pLfoShape, pLfoDetune, pLfoPitch });

    y = top;
    column(880, 216, y, "Pitch and play", { pOct, pSemi, pFine, pGlide, pMode, pVoices, pBend });
    column(880, 216, y, "Space", { pDlyMix, pDlyTime, pDlyFb, pRevMix, pRevSize, pRevDamp });
    column(880, 216, y, "Out", { pVolume, pEco, pThreads });
}

void SawhengeEditor::resized()
{
    content.setBounds(0, 0, kW, kH);
    content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) kW));
}

void SawhengeEditor::paint(juce::Graphics& g) { g.fillAll(theme.bg); }

void SawhengeEditor::Content::paint(juce::Graphics& g)
{
    const auto& t = ed.theme;
    const auto& f = ed.fonts;
    g.fillAll(t.bg);

    // wordmark with a trilithon
    g.setColour(t.text);
    g.fillRect(24.0f, 17.0f, 5.0f, 17.0f);
    g.fillRect(36.0f, 17.0f, 5.0f, 17.0f);
    g.fillRect(21.0f, 12.0f, 23.0f, 4.0f);
    g.setFont(f.h(30.0f));
    g.drawText("SAWHENGE", 54, 8, 170, 34, juce::Justification::centredLeft, false);
    g.setColour(t.line);
    g.fillRect(24, 48, kW - 48, 1);
    g.fillRect(24, 252, kW - 48, 1);

    // the count
    const auto& tab = ed.table;
    g.setColour(t.text);
    g.setFont(f.h(104.0f));
    auto num = [](int v) { return sawhengeFormat(pCount, (float) v); };
    g.drawText(num(tab.total), 20, 50, 210, 100, juce::Justification::centredLeft, false);
    g.setFont(f.t(13.0f));
    g.setColour(t.muted);
    g.drawText("saws on every note", 24, 146, 200, 16, juce::Justification::centredLeft, false);
    const juce::String labels[4] = { "Main", "Low octave", "High octave", "Sounding now" };
    const int vals[4] = { tab.nMain, tab.nLow, tab.nHigh, ed.sounding };
    for (int i = 0; i < 4; ++i) {
        const int yy = 170 + i * 18;
        g.setColour(t.muted);
        g.drawText(labels[i], 24, yy, 110, 16, juce::Justification::centredLeft, false);
        g.setColour(i == 3 && ed.sounding > 0 ? t.accent : t.text);
        g.drawText(num(vals[i]), 120, yy, 88, 16, juce::Justification::centredRight, false);
    }

    for (auto& h : ed.headings) {
        g.setColour(t.text);
        g.setFont(f.s(15.0f));
        g.drawText(h.text, h.x, h.y, h.w, 20, juce::Justification::centredLeft, false);
    }
}

juce::PopupMenu::Options SawhengeEditor::menuOptions(juce::Component& target)
{
    return juce::PopupMenu::Options().withTargetComponent(&target).withParentComponent(this).withMinimumWidth(150);
}

void SawhengeEditor::applyTheme()
{
    const bool dark = proc.theme == "dark" || (proc.theme != "light" && juce::Desktop::getInstance().isDarkModeActive());
    theme = Theme::make(dark);
    lightB.current = proc.theme == "light";
    darkB.current = proc.theme == "dark";
    autoB.current = !lightB.current && !darkB.current;
    menuLook.setColour(juce::PopupMenu::backgroundColourId, theme.raise);
    menuLook.setColour(juce::PopupMenu::textColourId, theme.text);
    menuLook.setColour(juce::PopupMenu::headerTextColourId, theme.muted);
    menuLook.setColour(juce::PopupMenu::highlightedBackgroundColourId, theme.accent);
    menuLook.setColour(juce::PopupMenu::highlightedTextColourId, theme.dark ? juce::Colour(0xff1a1208) : juce::Colour(0xfffff6ee));
    menuLook.setDefaultSansSerifTypeface(fonts.text);
    setLookAndFeel(&menuLook);
    repaint();
    content.repaint();
}

void SawhengeEditor::setThemeChoice(const juce::String& c) { proc.theme = c; applyTheme(); }

void SawhengeEditor::stepPatch(int delta)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram((proc.getCurrentProgram() + delta + n) % n);
}

void SawhengeEditor::showPatchMenu()
{
    juce::PopupMenu m;
    const auto& patches = factoryPatches();
    juce::StringArray groups;
    for (auto& pt : patches) groups.addIfNotAlreadyThere(pt.group);
    for (auto& grp : groups) {
        juce::PopupMenu sub;
        for (size_t i = 0; i < patches.size(); ++i)
            if (grp == patches[i].group) sub.addItem((int) i + 1, patches[i].name, true, proc.patchName == patches[i].name);
        m.addSubMenu(grp, sub);
    }
    juce::PopupMenu user;
    auto files = SawhengeProcessor::userPatchFolder().findChildFiles(juce::File::findFiles, false, "*.sawhenge");
    files.sort();
    for (int i = 0; i < files.size(); ++i) user.addItem(1000 + i, files[i].getFileNameWithoutExtension());
    if (files.isEmpty()) user.addItem(999, "Nothing saved yet", false);
    m.addSubMenu("Your patches", user);
    m.addSeparator();
    m.addItem(900, "Save patch as...");
    m.addItem(902, "Load patch file...");
    m.addItem(901, "Show patch folder");
    m.showMenuAsync(menuOptions(patchButton), [this, files](int r) {
        if (r >= 1 && r < 900) proc.setCurrentProgram(r - 1);
        else if (r >= 1000 && r - 1000 < files.size()) proc.loadPatch(files[r - 1000]);
        else if (r == 901) { auto d = SawhengeProcessor::userPatchFolder(); d.createDirectory(); d.revealToUser(); }
        else if (r == 900) savePatchAs();
        else if (r == 902) loadPatchFile();
    });
}

void SawhengeEditor::savePatchAs()
{
    auto dir = SawhengeProcessor::userPatchFolder();
    dir.createDirectory();
    chooser = std::make_unique<juce::FileChooser>("Save patch", dir.getChildFile(proc.patchName + ".sawhenge"), "*.sawhenge");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (f == juce::File()) return;
            if (!proc.savePatch(f.withFileExtension("sawhenge")))
                juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Patch not saved", "Sawhenge could not write to " + f.getFullPathName() + ". Check the folder is writable.");
        });
}

void SawhengeEditor::loadPatchFile()
{
    auto dir = SawhengeProcessor::userPatchFolder();
    dir.createDirectory();
    chooser = std::make_unique<juce::FileChooser>("Load patch", dir, "*.sawhenge");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (f == juce::File()) return;
            if (!proc.loadPatch(f))
                juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Patch not loaded", f.getFileName() + " is not a Sawhenge patch.");
        });
}

void SawhengeEditor::timerCallback()
{
    const float key[6] = { (float) effectiveCount(juce::roundToInt(proc.value(pCount)), proc.value(pEco) > 0.5f), proc.value(pShape), proc.value(pFocus), proc.value(pWidth), proc.value(pLow), proc.value(pHigh) };
    bool dirty = false;
    for (int i = 0; i < 6; ++i) if (std::abs(key[i] - layoutKey[i]) > 1e-4f) dirty = true;
    if (dirty) {
        for (int i = 0; i < 6; ++i) layoutKey[i] = key[i];
        table.layout(juce::roundToInt(key[0]), juce::roundToInt(key[1]), key[2], key[3], key[4], key[5]);
        content.repaint(0, 48, 232, 204);
    }
    const int s = proc.engine.sounding.load(std::memory_order_relaxed);
    if (s != sounding) { sounding = s; content.repaint(0, 160, 232, 92); }
    static float lastDetune = -1;
    const float det = proc.value(pDetune);
    static int frame = 0;
    ++frame;
    if (sounding > 0 && frame % 3 == 0) { // the blade moves at 10 frames a second
        henge.time += 0.1;
        const int w = proc.scopeWrite.load(std::memory_order_relaxed);
        for (int i = 0; i < SawhengeProcessor::kScope; ++i) scope[i] = proc.scope[(w + i) & (SawhengeProcessor::kScope - 1)];
        if (dirty || std::abs(det - lastDetune) > 1e-4f) henge.repaint();
        else henge.repaint(0, 0, henge.getWidth(), henge.getHeight() - 29);
    } else if (sounding == 0 && (dirty || std::abs(det - lastDetune) > 1e-4f)) henge.repaint();
    else if (dirty) henge.repaint();
    lastDetune = det;
    if (patchButton.getButtonText() != proc.patchName) patchButton.setButtonText(proc.patchName);
    curve1.refresh();
    curve2.refresh();
    if (proc.theme == "auto" && theme.dark != juce::Desktop::getInstance().isDarkModeActive()) applyTheme();
}

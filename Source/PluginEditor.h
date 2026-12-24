#pragma once
#include "PluginProcessor.h"

struct Theme {
    juce::Colour bg, raise, text, muted, line, accent, stone, sky;
    bool dark = true;
    static Theme make(bool dark);
};

struct Fonts {
    juce::Typeface::Ptr text, strong, hero;
    Fonts();
    juce::Font t(float h) const { return juce::Font(juce::FontOptions(text).withHeight(h)); }
    juce::Font s(float h) const { return juce::Font(juce::FontOptions(strong).withHeight(h)); }
    juce::Font h(float hh) const { return juce::Font(juce::FontOptions(hero).withHeight(hh)); }
};

class SawhengeEditor;

// One parameter as a ruled line: label, value, and a hairline that fills with the setting.
class Row : public juce::Component {
public:
    Row(SawhengeEditor&, int paramIndex);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
private:
    void showMenu();
    void nudge(float deltaNorm);
    SawhengeEditor& ed;
    int p;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    float value = 0, dragStart = 0;
    bool choice = false, dragging = false;
};

class IconButton : public juce::Button {
public:
    IconButton(SawhengeEditor&, const juce::String& name, const char* svgPath);
    void paintButton(juce::Graphics&, bool over, bool down) override;
private:
    SawhengeEditor& ed;
    juce::Path icon;
};

class TextLink : public juce::Button {
public:
    TextLink(SawhengeEditor&, const juce::String& text);
    void paintButton(juce::Graphics&, bool over, bool down) override;
    bool current = false, strongFace = false;
private:
    SawhengeEditor& ed;
};

// The picture: a saw blade rising behind the stones. One tooth per saw.
class HengeView : public juce::Component {
public:
    explicit HengeView(SawhengeEditor& e) : ed(e) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics&) override;
    double time = 0;
private:
    SawhengeEditor& ed;
};

class CurveView : public juce::Component {
public:
    CurveView(SawhengeEditor& e, int firstParam) : ed(e), base(firstParam) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics&) override;
    void refresh();
private:
    SawhengeEditor& ed;
    int base;
    float key[4] = { -1, -1, -1, -1 };
    std::vector<float> db;
};

class SawhengeEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SawhengeEditor(SawhengeProcessor&);
    ~SawhengeEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    SawhengeProcessor& proc;
    Theme theme;
    Fonts fonts;
    sawhenge::SwarmTable table; // UI copy of the swarm layout
    float scope[SawhengeProcessor::kScope] = {};
    int sounding = 0;
    void applyTheme();

private:
    struct Content : juce::Component {
        explicit Content(SawhengeEditor& e) : ed(e) {}
        void paint(juce::Graphics&) override;
        SawhengeEditor& ed;
    } content;
    struct Heading { juce::String text; int x, y, w; };
    std::vector<Heading> headings;
    juce::OwnedArray<Row> rows;
    HengeView henge;
    CurveView curve1, curve2;
    IconButton prev, next;
    TextLink patchButton, saveB, loadB, lightB, darkB, autoB;
    juce::LookAndFeel_V4 menuLook;
    std::unique_ptr<juce::FileChooser> chooser;
    float layoutKey[6] = { -1, 0, 0, 0, 0, 0 };

    void timerCallback() override;
    void build();
    void column(int x, int w, int& y, const juce::String& title, std::initializer_list<int> params);
    void showPatchMenu();
    void savePatchAs();
    void loadPatchFile();
    void stepPatch(int delta);
    void setThemeChoice(const juce::String&);
    juce::PopupMenu::Options menuOptions(juce::Component& target);
    friend class Row;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SawhengeEditor)
};

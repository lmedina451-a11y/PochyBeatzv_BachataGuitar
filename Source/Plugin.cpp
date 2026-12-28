#include "Engine.h"
using namespace juce;
struct Ctl { const char *id, *name; float lo, hi, def; };
static const Ctl ctls[] = {{"vol","Volume",-48,12,0},{"pan","Pan",-1,1,0},{"reverb","Reverb",0,1,.2f},{"delay","Delay",0,1,.08f},
 {"chorus","Chorus",0,1,.1f},{"attack","Attack",0,500,4},{"release","Release",20,3000,300},{"vel","Velocidad",.2f,2.5f,1},
 {"low","EQ Low",-12,12,0},{"mid","EQ Mid",-12,12,0},{"high","EQ High",-12,12,0},{"width","Stereo Width",0,2,1},
 {"filter","Filter",200,20000,20000},{"pitch","Pitch",-12,12,0},{"fine","Fine Tune",-100,100,0}};

struct Plugin : AudioProcessor {
  static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& c : ctls) l.add(std::make_unique<AudioParameterFloat>(ParameterID{c.id,1}, c.name,
      NormalisableRange<float>(c.lo, c.hi, String(c.id) == "pitch" ? 1.f : .01f), c.def));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"sustain",1}, "Sustain", false));
    return l;
  }
  AudioProcessorValueTreeState state{*this, nullptr, "PochyBeatzv", layout()};
  std::vector<Preset> presets = makePresets();
  Shared sh; Synthesiser synth; MidiKeyboardState keys; int current = 0; bool held = false; String sampleDir;
  dsp::ProcessorDuplicator<dsp::IIR::Filter<float>, dsp::IIR::Coefficients<float>> lo, mid, hi;
  dsp::StateVariableTPTFilter<float> filter; dsp::Chorus<float> chorus; dsp::DelayLine<float> echo{192000}; Reverb reverb;

  Plugin() : AudioProcessor(BusesProperties().withOutput("Out", AudioChannelSet::stereo(), true)) {
    sh.attack = raw("attack"); sh.release = raw("release"); sh.pitch = raw("pitch"); sh.fine = raw("fine"); sh.velSens = raw("vel");
    for (int i = 0; i < 24; ++i) synth.addVoice(new Voice(sh));
    synth.addSound(new Sound()); select(0);
  }
  std::atomic<float>* raw(const char* id) { return state.getRawParameterValue(id); }
  void set(const char* id, float v) { auto* p = state.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }
  void select(int i) {
    current = (i + (int) presets.size()) % (int) presets.size();
    auto& p = presets[(size_t) current];
    { const ScopedLock l(getCallbackLock()); sh.tone = p; }
    set("attack",p.attack); set("release",p.release); set("reverb",p.reverb); set("delay",p.delay); set("chorus",p.chorus);
    set("width",p.width); set("low",p.low); set("mid",p.mid); set("high",p.high); set("filter",20000);
  }
  // Muestras: <carpeta>/<Categoría>/<pluck|mute>_<notaMIDI>_<velMax>_<rr>.wav
  int loadSamples(const File& dir) {
    AudioFormatManager fm; fm.registerBasicFormats(); Bank bank;
    for (auto& f : dir.findChildFiles(File::findFiles, true, "*.wav")) {
      auto t = StringArray::fromTokens(f.getFileNameWithoutExtension(), "_", "");
      std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
      if (t.size() != 4 || r == nullptr || r->lengthInSamples > r->sampleRate * 30) continue;
      auto s = std::make_shared<Sample>();
      s->audio.setSize((int) r->numChannels, (int) r->lengthInSamples);
      r->read(&s->audio, 0, (int) r->lengthInSamples, 0, true, true);
      s->rate = r->sampleRate; s->category = f.getParentDirectory().getFileName();
      s->art = t[0] == "mute" ? 1 : 0; s->note = t[1].getIntValue(); s->vel = t[2].getIntValue(); s->rr = t[3].getIntValue();
      bank.push_back(s);
    }
    const int n = (int) bank.size();
    { const ScopedLock l(getCallbackLock()); synth.allNotesOff(0, false); sh.bank.swap(bank); sampleDir = dir.getFullPathName(); }
    return n;
  }
  void prepareToPlay(double sr, int block) override {
    synth.setCurrentPlaybackSampleRate(sr); dsp::ProcessSpec spec{sr, (uint32) block, 2};
    lo.prepare(spec); mid.prepare(spec); hi.prepare(spec); filter.prepare(spec); chorus.prepare(spec); echo.prepare(spec);
    echo.setDelay((float) jmin(191000.0, sr * .36)); reverb.setSampleRate(sr); reverb.reset();
  }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
  void processBlock(AudioBuffer<float>& a, MidiBuffer& midi) override {
    ScopedNoDenormals nd; a.clear(); const int n = a.getNumSamples();
    keys.processNextMidiBuffer(midi, 0, n, true);
    MidiBuffer notes;
    for (const auto m : midi) { auto msg = m.getMessage();
      // keyswitches: C0 = abierta, C#0 = apagada
      if (msg.isNoteOnOrOff() && (msg.getNoteNumber() == 24 || msg.getNoteNumber() == 25)) { if (msg.isNoteOn()) sh.articulation = msg.getNoteNumber() - 24; }
      else notes.addEvent(msg, m.samplePosition); }
    const bool sus = *raw("sustain") > .5f;
    if (sus != held) { held = sus; for (int c = 1; c <= 16; ++c) synth.handleSustainPedal(c, sus); }
    synth.renderNextBlock(a, notes, 0, n);
    dsp::AudioBlock<float> block(a); dsp::ProcessContextReplacing<float> ctx(block);
    const double sr = getSampleRate(); using C = dsp::IIR::ArrayCoefficients<float>;
    *lo.state = C::makeLowShelf(sr, 200.f, .7f, Decibels::decibelsToGain(raw("low")->load()));
    *mid.state = C::makePeakFilter(sr, 1200.f, .8f, Decibels::decibelsToGain(raw("mid")->load()));
    *hi.state = C::makeHighShelf(sr, 4500.f, .7f, Decibels::decibelsToGain(raw("high")->load()));
    lo.process(ctx); mid.process(ctx); hi.process(ctx);
    filter.setCutoffFrequency(jmin(raw("filter")->load(), (float) sr * .45f)); filter.process(ctx);
    chorus.setRate(.8f); chorus.setDepth(.2f); chorus.setCentreDelay(9); chorus.setMix(*raw("chorus") * .5f); chorus.process(ctx);
    const float dl = *raw("delay");
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) {
      float x = a.getSample(c, i), d = echo.popSample(c); echo.pushSample(c, x + d * .32f); a.setSample(c, i, x + d * dl); }
    const float rv = *raw("reverb");
    reverb.setParameters({.6f, .45f, rv * .4f, 1.f - rv * .3f, 1.f, 0.f});
    reverb.processStereo(a.getWritePointer(0), a.getWritePointer(1), n);
    const float w = *raw("width"), pan = *raw("pan"), v = Decibels::decibelsToGain(raw("vol")->load());
    for (int i = 0; i < n; ++i) { float l = a.getSample(0, i), r = a.getSample(1, i), m = (l + r) * .5f, s = (l - r) * .5f * w;
      a.setSample(0, i, (m + s) * v * jmin(1.f, 1 - pan)); a.setSample(1, i, (m - s) * v * jmin(1.f, 1 + pan)); }
  }
  ValueTree snapshot() { auto t = state.copyState(); t.setProperty("preset", current, nullptr); t.setProperty("samples", sampleDir, nullptr); return t; }
  void restore(const ValueTree& t) {
    if (!t.hasType(state.state.getType())) return;
    select((int) t.getProperty("preset", 0)); state.replaceState(t);
    File d(t.getProperty("samples").toString()); if (d.isDirectory()) loadSamples(d);
  }
  void getStateInformation(MemoryBlock& m) override { if (auto x = snapshot().createXml()) copyXmlToBinary(*x, m); }
  void setStateInformation(const void* d, int s) override { if (auto x = getXmlFromBinary(d, s)) restore(ValueTree::fromXml(*x)); }
  AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const String getName() const override { return "PochyBeatzv - Bachata Guitar"; }
  bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 5; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {} const String getProgramName(int) override { return {}; }
  void changeProgramName(int, const String&) override {}
};

static const Colour gold(0xffffc62e), blue(0xff1477ff), silver(0xffd9e0ea), night(0xff050a18);

struct Editor : AudioProcessorEditor, ListBoxModel {
  Plugin& p; LookAndFeel_V4 look;
  Slider knobs[15]; Label labels[15]; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att[15];
  ToggleButton sustain{"Sustain"}, onlyFav{"Favoritos"};
  std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> susAtt;
  TextButton prev{"<"}, next{">"}, fav{"Favorito"}, save{"Guardar"}, load{"Cargar"}, samples{"Muestras"};
  Label title; TextEditor search; ComboBox cat; ListBox list{"", this};
  MidiKeyboardComponent kb; std::vector<int> shown; std::unique_ptr<FileChooser> chooser;
  std::unique_ptr<PropertiesFile> prefs; StringArray favs;

  Editor(Plugin& pr) : AudioProcessorEditor(pr), p(pr), kb(pr.keys, MidiKeyboardComponent::horizontalKeyboard) {
    PropertiesFile::Options o; o.applicationName = "BachataGuitar"; o.folderName = "PochyBeatzv"; o.filenameSuffix = "settings";
    prefs = std::make_unique<PropertiesFile>(o); favs.addTokens(prefs->getValue("favs"), "|", "");
    look.setColour(Slider::rotarySliderFillColourId, gold); look.setColour(Slider::thumbColourId, blue);
    look.setColour(TextButton::buttonColourId, Colour(0xff10295c)); look.setColour(ListBox::backgroundColourId, night);
    setLookAndFeel(&look);
    for (int i = 0; i < 15; ++i) {
      auto& k = knobs[i]; k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); k.setTextBoxStyle(Slider::TextBoxBelow, false, 72, 18);
      labels[i].setText(ctls[i].name, dontSendNotification); labels[i].setJustificationType(Justification::centred);
      addAndMakeVisible(k); addAndMakeVisible(labels[i]);
      att[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state, ctls[i].id, k);
    }
    for (Component* c : std::initializer_list<Component*>{&sustain,&onlyFav,&prev,&next,&fav,&save,&load,&samples,&title,&search,&cat,&list,&kb}) addAndMakeVisible(c);
    susAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.state, "sustain", sustain);
    title.setJustificationType(Justification::centred);
    search.setTextToShowWhenEmpty("Buscar sonido...", silver.withAlpha(.6f));
    cat.addItem(String::fromUTF8("Todas las categorías"), 1);
    StringArray cats; for (auto& x : p.presets) cats.addIfNotAlreadyThere(x.category);
    cat.addItemList(cats, 2); cat.setSelectedId(1, dontSendNotification);
    search.onTextChange = [this] { refresh(); }; cat.onChange = [this] { refresh(); }; onlyFav.onClick = [this] { refresh(); };
    prev.onClick = [this] { step(-1); }; next.onClick = [this] { step(1); };
    fav.onClick = [this] { auto n = p.presets[(size_t) p.current].name;
      if (favs.contains(n)) favs.removeString(n); else favs.add(n);
      prefs->setValue("favs", favs.joinIntoString("|")); prefs->saveIfNeeded(); refresh(); };
    save.onClick = [this] { choose("Guardar preset", "*.pbzv", FileBrowserComponent::saveMode, [this](File f) {
      if (auto x = p.snapshot().createXml()) x->writeTo(f.withFileExtension("pbzv")); }); };
    load.onClick = [this] { choose("Cargar preset", "*.pbzv", FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](File f) {
      if (auto x = parseXML(f)) { p.restore(ValueTree::fromXml(*x)); update(); } }); };
    samples.onClick = [this] { choose("Carpeta de muestras WAV", "", FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this](File f) {
      int n = p.loadSamples(f); title.setText(String(n) + " muestras cargadas", dontSendNotification); }); };
    kb.setAvailableRange(0, 127); kb.setOctaveForMiddleC(3); kb.setLowestVisibleKey(36); kb.setKeyWidth(24);
    setSize(1100, 660); refresh(); update();
  }
  ~Editor() override { setLookAndFeel(nullptr); }
  void choose(const String& t, const String& filter, int flags, std::function<void(File)> fn) {
    chooser = std::make_unique<FileChooser>(t, File::getSpecialLocation(File::userDocumentsDirectory), filter);
    chooser->launchAsync(flags, [fn](const FileChooser& c) { if (c.getResult() != File()) fn(c.getResult()); });
  }
  void refresh() {
    shown.clear();
    for (int i = 0; i < (int) p.presets.size(); ++i) { auto& x = p.presets[(size_t) i];
      if (x.name.containsIgnoreCase(search.getText()) && (cat.getSelectedId() == 1 || x.category == cat.getText())
          && (!onlyFav.getToggleState() || favs.contains(x.name))) shown.push_back(i); }
    list.updateContent(); list.repaint();
  }
  void update() { title.setText(p.presets[(size_t) p.current].name, dontSendNotification); list.repaint(); }
  void step(int d) {
    if (shown.empty()) return;
    auto it = std::find(shown.begin(), shown.end(), p.current);
    int n = (int) shown.size(), row = it == shown.end() ? 0 : ((int) (it - shown.begin()) + d + n) % n;
    p.select(shown[(size_t) row]); list.scrollToEnsureRowIsOnscreen(row); update();
  }
  int getNumRows() override { return (int) shown.size(); }
  void paintListBoxItem(int row, Graphics& g, int w, int h, bool) override {
    if (row >= (int) shown.size()) return;
    const int i = shown[(size_t) row]; const bool on = i == p.current;
    if (on) g.fillAll(gold);
    g.setColour(on ? night : Colours::white); g.setFont(14.f);
    g.drawText((favs.contains(p.presets[(size_t) i].name) ? "* " : "") + p.presets[(size_t) i].name, 6, 0, w - 8, h, Justification::centredLeft);
  }
  void listBoxItemClicked(int row, const MouseEvent&) override { if (row < (int) shown.size()) { p.select(shown[(size_t) row]); update(); } }

  void paint(Graphics& g) override {
    g.fillAll(night);
    g.setGradientFill(ColourGradient(Colour(0xff0b56c9), 0, 55, Colour(0xffff9a3c), 0, 300, false)); g.fillRect(0, 55, 820, 260);
    g.setColour(Colour(0xffffe9a0)); g.fillEllipse(590, 190, 60, 60);
    g.setColour(Colour(0xff073b72)); g.fillRect(0, 235, 820, 80);
    // bandera dominicana
    g.setColour(Colours::white); g.fillRect(14, 68, 130, 84);
    g.setColour(Colour(0xff00338d)); g.fillRect(14, 68, 57, 36); g.fillRect(87, 116, 57, 36);
    g.setColour(Colour(0xffce1126)); g.fillRect(87, 68, 57, 36); g.fillRect(14, 116, 57, 36);
    // guitarra con cutaway
    Path body; body.startNewSubPath(90, 230);
    body.cubicTo(80, 140, 200, 130, 250, 180); body.cubicTo(285, 205, 320, 140, 385, 145);
    body.cubicTo(410, 155, 360, 185, 390, 200); body.cubicTo(450, 250, 390, 318, 310, 300);
    body.cubicTo(270, 290, 250, 285, 220, 305); body.cubicTo(150, 340, 95, 300, 90, 230); body.closeSubPath();
    g.setColour(Colour(0xfff2b54a)); g.fillPath(body); g.setColour(Colour(0xff7a2e12)); g.strokePath(body, PathStrokeType(7));
    g.setColour(night); g.fillEllipse(265, 190, 70, 70); g.setColour(gold); g.drawEllipse(260, 185, 80, 80, 4);
    g.setColour(Colour(0xff2a1408)); g.drawLine(300, 218, 640, 105, 28); g.fillRect(150, 235, 18, 65);
    g.setColour(Colour(0xff7a2e12)); g.drawLine(635, 107, 715, 80, 40);
    g.setColour(silver); for (int i = 0; i < 6; ++i) g.drawLine(159.f, 250.f + i * 7, 660.f, 88.f + i * 5, 1.f);
    g.setFont(Font(FontOptions(52.f, Font::bold | Font::italic)));
    g.setColour(Colours::white); g.drawText("Bachata", 430, 235, 200, 60, Justification::right);
    g.setColour(gold); g.drawText("Guitar", 640, 235, 170, 60, Justification::left);
    g.setFont(Font(FontOptions(22.f, Font::bold | Font::italic)));
    g.setColour(Colours::white); g.drawText("Pochy", 16, 12, 60, 30, Justification::left);
    g.setColour(gold); g.drawText("Beatzv", 76, 12, 90, 30, Justification::left);
    g.setColour(blue); g.drawRoundedRectangle(6, 320, 1088, 236, 12, 2); g.drawLine(0, 54, 1100, 54, 2);
  }
  void resized() override {
    prev.setBounds(190, 12, 34, 32); title.setBounds(228, 12, 380, 32); next.setBounds(612, 12, 34, 32);
    fav.setBounds(670, 12, 90, 32); save.setBounds(766, 12, 90, 32); load.setBounds(862, 12, 90, 32); samples.setBounds(958, 12, 110, 32);
    search.setBounds(826, 62, 266, 26); cat.setBounds(826, 92, 160, 26); onlyFav.setBounds(992, 92, 100, 26); list.setBounds(826, 122, 266, 192);
    for (int i = 0; i < 15; ++i) { int x = 20 + (i % 8) * 134, y = 326 + (i / 8) * 114;
      labels[i].setBounds(x, y, 120, 18); knobs[i].setBounds(x, y + 18, 120, 90); }
    sustain.setBounds(980, 480, 100, 30); kb.setBounds(6, 562, 1088, 92);
  }
};
AudioProcessorEditor* Plugin::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Plugin(); }

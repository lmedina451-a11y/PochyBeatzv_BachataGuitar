#pragma once
#include <JuceHeader.h>
// Presets, banco de muestras WAV y voz (multisample o cuerda modelada).
struct Preset { juce::String name, category;
  float bright, decay, pick, body, detune, attack, release, reverb, delay, chorus, width, low, mid, high; };

inline std::vector<Preset> makePresets() {
  // nombre, categoría, brillo, decay(s), púa, cuerpo, detune, reverb, chorus, low, mid, high
  struct B { const char* n; const char* c; float br, de, pk, bo, dt, rv, ch, lo, md, hi; };
  static const B bases[] = {
   {"Quinto RD","Quinto",.82f,2.4f,.13f,.25f,5,.22f,.12f,-1,1,4}, {"Quinto brillante","Quinto",.95f,2.6f,.09f,.18f,6,.24f,.18f,-3,0,6},
   {"Quinto seco","Quinto",.75f,.8f,.12f,.2f,2,.04f,0,-1,2,2}, {"Quinto agresivo","Quinto",.98f,1.7f,.06f,.3f,8,.14f,.08f,0,4,5},
   {"Quinto tradicional","Quinto",.68f,2.0f,.18f,.4f,4,.18f,0,1,2,2}, {"Quinto moderno","Quinto",.88f,3.0f,.11f,.22f,9,.32f,.35f,-1,-2,5},
   {"Aguda brillante","Agudas",.93f,2.2f,.10f,.15f,4,.2f,.1f,-5,0,6}, {"Aguda fina","Agudas",.84f,1.8f,.08f,.1f,2,.15f,.05f,-7,1,4},
   {"Aguda cristalina","Agudas",1,3.2f,.15f,.1f,7,.35f,.28f,-6,-3,7}, {"Aguda romántica","Agudas",.7f,3.4f,.22f,.25f,6,.42f,.22f,-2,0,2},
   {"Aguda limpia","Agudas",.8f,2.5f,.2f,.15f,0,.08f,0,-3,-1,3},
   {"Fine Guitar","Finas",.76f,2.1f,.16f,.2f,3,.16f,.05f,-3,0,3}, {"Nylon Fine","Finas",.55f,1.9f,.21f,.35f,2,.14f,0,-1,0,1},
   {"Bachata Soft","Finas",.42f,2.6f,.28f,.4f,4,.28f,.15f,1,-1,-1}, {"Bachata Romantic","Finas",.6f,3.3f,.24f,.38f,7,.4f,.25f,0,-1,1},
   {"Sweet Guitar","Finas",.64f,3.0f,.3f,.3f,5,.3f,.3f,0,1,1},
   {"Gruesa cálida","Gruesas",.4f,2.8f,.25f,.65f,4,.18f,.05f,4,0,-3}, {"Gruesa profunda","Gruesas",.3f,3.5f,.3f,.8f,5,.25f,0,6,-2,-4},
   {"Guitar Body","Gruesas",.5f,2.0f,.34f,.95f,2,.1f,0,3,3,-2}, {"Bachata Low","Gruesas",.46f,2.3f,.19f,.7f,3,.12f,0,5,1,-1},
   {"Bachata romántica","Romántica",.62f,3.6f,.23f,.35f,8,.45f,.24f,1,-1,2}, {"Bachata tradicional","Tradicional",.72f,1.9f,.17f,.45f,4,.14f,0,1,2,1},
   {"Bachata moderna","Moderna",.86f,2.8f,.12f,.22f,10,.3f,.42f,2,-3,4}, {"Bachata en vivo","En vivo",.8f,2.2f,.14f,.4f,7,.38f,.1f,0,3,2},
   {"Bachata triste","Triste",.45f,4.0f,.26f,.45f,9,.5f,.2f,1,-2,-2}, {"Bachata alegre","Alegre",.9f,1.6f,.11f,.25f,6,.18f,.15f,-1,2,4},
   {"Guitarra estéreo","Estéreo",.78f,2.7f,.15f,.3f,14,.26f,.45f,0,0,2}, {"Guitarra ambiental","Ambientales",.58f,4.5f,.2f,.3f,11,.7f,.4f,-1,-2,1},
   {"Guitarra acústica","Acústicas",.7f,2.4f,.19f,.6f,1,.12f,0,1,0,1}, {"Guitarra melódica","Melódicas",.74f,3.1f,.14f,.3f,5,.27f,.18f,-1,3,2}};
  // sufijo, factores de brillo/decay/púa, offset reverb, delay
  struct V { const char* n; float br, de, pk, rv, dl; };
  static const V vars[] = {{"Natural",1,1,1,0,.08f},{"Estudio",1.04f,.92f,.9f,-.08f,0},{"Cálida",.78f,1.08f,1.25f,.03f,.06f},
   {"Brillo",1.18f,1.03f,.75f,.02f,.1f},{"Corta",1.02f,.48f,1.05f,-.05f,.03f},{"Larga",.96f,1.55f,1.1f,.08f,.14f},
   {"Sala",.93f,1,1,.2f,.07f},{"Eco",.98f,1.1f,.95f,.06f,.3f},{"Puente",1.1f,.85f,.5f,0,.09f},
   {"Boca",.86f,1.15f,1.75f,.04f,.11f},{"Íntima",.66f,.9f,1.45f,-.1f,.02f}};
  std::vector<Preset> out;
  for (auto& b : bases) for (auto& v : vars)
    out.push_back({ juce::String::fromUTF8(b.n) + " - " + juce::String::fromUTF8(v.n), juce::String::fromUTF8(b.c),
      juce::jlimit(.1f,1.f,b.br*v.br), b.de*v.de, juce::jlimit(.04f,.48f,b.pk*v.pk), b.bo, b.dt, b.br>.9f?1.f:4.f, 180+b.de*60*v.de,
      juce::jlimit(0.f,1.f,b.rv+v.rv), v.dl, b.ch, juce::jlimit(.6f,1.8f,.8f+b.dt*.06f), b.lo, b.md, b.hi });
  return out;
}

struct Sample { juce::AudioBuffer<float> audio; double rate; juce::String category; int art, note, vel, rr; };
using Bank = std::vector<std::shared_ptr<Sample>>;

struct Shared { Preset tone; Bank bank; int articulation = 0, rr = 0;
  std::atomic<float> *attack{}, *release{}, *pitch{}, *fine{}, *velSens{}; };

struct Sound : juce::SynthesiserSound { bool appliesToNote(int) override { return true; } bool appliesToChannel(int) override { return true; } };

struct Voice : juce::SynthesiserVoice {
  explicit Voice(Shared& s) : sh(s) {}
  Shared& sh; static constexpr int N = 16384;
  float buf[2][N]{}, last[2]{}, env = 0, rel = 1, amp = 0, bend = 0, bodyZ1[2]{}, bodyZ2[2]{};
  int w = 0, note = 60, art = 0; double pos = 0; std::shared_ptr<Sample> smp; juce::Random rng;
  bool canPlaySound(juce::SynthesiserSound*) override { return true; }
  double freq(int c) const { return juce::MidiMessage::getMidiNoteInHertz(note)
    * std::pow(2.0, (sh.pitch->load() + bend + (sh.fine->load() + (c ? 1 : -1) * sh.tone.detune * .5f) / 100.0) / 12.0); }

  std::shared_ptr<Sample> find(int vel) {
    std::vector<std::shared_ptr<Sample>> best; int bestScore = 1000000;
    for (auto& s : sh.bank) {
      if (s->category != sh.tone.category || s->art != art || std::abs(s->note - note) > 6) continue;
      int score = std::abs(s->note - note) * 1000 + (s->vel >= vel ? s->vel - vel : 500 + vel - s->vel);
      if (score < bestScore) { best.clear(); bestScore = score; }
      if (score == bestScore) best.push_back(s);
    }
    return best.empty() ? nullptr : best[(size_t) sh.rr++ % best.size()];
  }

  void startNote(int n, float velocity, juce::SynthesiserSound*, int wheel) override {
    note = n; art = sh.articulation; pitchWheelMoved(wheel); env = 0; rel = 1; pos = 0; w = 0;
    amp = std::pow(velocity, sh.velSens->load()); smp = find(juce::roundToInt(velocity * 127));
    for (int c = 0; c < 2; ++c) {
      std::fill(buf[c], buf[c] + N, 0.f); last[c] = bodyZ1[c] = bodyZ2[c] = 0;
      int len = juce::jlimit(4, N - 4, (int) (getSampleRate() / freq(c))), p = juce::jmax(1, (int) (len * sh.tone.pick));
      std::vector<float>::size_type size = (size_t) len; float lp = 0, mean = 0;
      float k = juce::jlimit(.05f, 1.f, sh.tone.bright * (.45f + .55f * velocity) * (art ? .6f : 1.f));
      static thread_local std::vector<float> e; e.resize(size);
      for (auto& x : e) { lp += k * (rng.nextFloat() * 2 - 1 - lp); x = lp; mean += lp / len; }
      for (int i = 0; i < len; ++i) buf[c][N - len + i] = (e[(size_t) i] - mean) - .9f * (e[(size_t) ((i + len - p) % len)] - mean);
    }
  }
  void stopNote(float, bool tail) override {
    if (!tail) { clearCurrentNote(); smp.reset(); return; }
    rel = (float) std::exp(-6.9 / (getSampleRate() * juce::jmax(.01f, sh.release->load() * .001f)));
  }
  void pitchWheelMoved(int v) override { bend = 2.f * (v - 8192) / 8192.f; }
  void controllerMoved(int, int) override {}
  using juce::SynthesiserVoice::renderNextBlock;
  void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override {
    if (!isVoiceActive()) return;
    const double sr = getSampleRate();
    const float step = 1.f / (float) juce::jmax(1.0, sr * sh.attack->load() * .001);
    const float s = .48f - .4f * sh.tone.bright, t60 = art ? .18f : sh.tone.decay;
    float len[2], g[2];
    for (int c = 0; c < 2; ++c) { double f = freq(c); len[c] = juce::jlimit(2.f, N - 3.f, (float) (sr / f) - s); g[c] = (float) std::pow(.001, 1.0 / (f * t60)); }
    // resonancia de la caja (~180 Hz)
    const float r = (float) std::exp(-juce::MathConstants<double>::pi * 90 / sr), a1 = 2 * r * (float) std::cos(juce::MathConstants<double>::twoPi * 180 / sr);
    const double ratio = smp ? freq(0) / juce::MidiMessage::getMidiNoteInHertz(smp->note) * smp->rate / sr : 0;
    float peak = 0;
    for (int i = start; i < start + num; ++i) {
      if (rel < 1) env *= rel; else env = juce::jmin(1.f, env + step);
      for (int c = 0; c < 2; ++c) {
        float x = 0;
        if (smp) {
          int p = (int) pos;
          if (p + 1 >= smp->audio.getNumSamples()) { clearCurrentNote(); smp.reset(); return; }
          auto* d = smp->audio.getReadPointer(juce::jmin(c, smp->audio.getNumChannels() - 1));
          x = d[p] + (float) (pos - p) * (d[p + 1] - d[p]);
        } else {
          float rp = (float) w - len[c]; if (rp < 0) rp += N;
          int a = (int) rp; float fr = rp - a, y = buf[c][a % N] * (1 - fr) + buf[c][(a + 1) % N] * fr;
          buf[c][w] = g[c] * ((1 - s) * y + s * last[c]); last[c] = y;
          float body = y * (1 - r) + a1 * bodyZ1[c] - r * r * bodyZ2[c]; bodyZ2[c] = bodyZ1[c]; bodyZ1[c] = body;
          x = y + body * sh.tone.body;
        }
        peak = juce::jmax(peak, std::abs(x * env));
        out.addSample(juce::jmin(c, out.getNumChannels() - 1), i, x * env * amp * .35f);
      }
      w = (w + 1) % N; pos += ratio;
    }
    if ((rel < 1 || !smp) && peak < .0001f) { clearCurrentNote(); smp.reset(); }
  }
};

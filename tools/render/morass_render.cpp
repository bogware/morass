/*
    morass-render: Morass without a host.

    Lists the parameters and factory presets as JSON, and renders an audio file
    through the vocal chain with a preset and any parameter changes, so a person or
    an agent can hear (and measure) what a setting does to a take before putting
    Morass on a track. The parameter tree, the presets and the mapping onto the
    chain are the plug-in's own (Parameters.h, FactoryPresets.h, ChainMapping.h),
    so a render sounds as the plug-in does with the same values.

        morass-render --list-params
        morass-render --list-presets
        morass-render --in take.wav --out shaped.wav [--preset "Gentle Polish"]   (--in @tone: a test signal)
                      [--set reverbMix=12 --set compThresh=-20] [--tail 2]

    The output is 24-bit WAV at the input's sample rate and channel count (a mono
    take comes back stereo, since the doubler and reverb are stereo), lined up with
    the input: the chain's lookahead and oversampling latency is taken off the start.
    A JSON summary goes to stdout; errors go to stderr with exit code 1 (bad usage
    2), so a script can tell what went wrong.
*/

#include "ChainMapping.h"
#include "Parameters.h"
#include "presets/PresetManager.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <iostream>

namespace
{
    // A processor that only owns the parameter tree, as the preset test does.
    class StubProcessor : public juce::AudioProcessor
    {
    public:
        StubProcessor() : apvts (*this, nullptr, "PARAMETERS", morass::createParameterLayout()) {}

        const juce::String getName() const override { return "morass-render"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }
        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}

        juce::AudioProcessorValueTreeState apvts;
    };

    int fail (const juce::String& message, int code = 1)
    {
        std::cerr << "morass-render: " << message << '\n';
        return code;
    }

    juce::var paramsJson (juce::AudioProcessorValueTreeState& apvts)
    {
        juce::Array<juce::var> list;
        for (auto* p : apvts.processor.getParameters())
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (p);
            if (r == nullptr)
                continue;
            auto* o = new juce::DynamicObject();
            const auto& range = r->getNormalisableRange();
            o->setProperty ("id", r->getParameterID());
            o->setProperty ("name", r->getName (64));
            o->setProperty ("label", r->getLabel());
            o->setProperty ("min", range.start);
            o->setProperty ("max", range.end);
            o->setProperty ("default", range.convertFrom0to1 (r->getDefaultValue()));
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
            {
                o->setProperty ("kind", "choice");
                juce::Array<juce::var> choices;
                for (auto& s : c->choices)
                    choices.add (s);
                o->setProperty ("choices", choices);
            }
            else if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
                o->setProperty ("kind", "bool");
            else
                o->setProperty ("kind", "float");
            list.add (juce::var (o));
        }
        return list;
    }

    juce::var presetsJson (morass::PresetManager& pm)
    {
        juce::Array<juce::var> list;
        for (int i = 0; i < pm.getNumFactoryPresets(); ++i)
        {
            const auto info = pm.getPresetInfo (i);
            auto* o = new juce::DynamicObject();
            o->setProperty ("name", info.name);
            o->setProperty ("category", info.category);
            juce::Array<juce::var> tags;
            for (auto& t : info.tags)
                tags.add (t);
            o->setProperty ("tags", tags);
            o->setProperty ("notes", info.notes);
            auto* values = new juce::DynamicObject();
            for (const auto& [k, v] : info.values)
                values->setProperty (k, v);
            o->setProperty ("values", juce::var (values));
            list.add (juce::var (o));
        }
        return list;
    }

    // Sets one parameter from its plain value (dB, Hz, ms, 0-100, or a choice's
    // index or name), refusing an unknown id or a value out of range.
    juce::String setPlain (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& text)
    {
        auto* p = apvts.getParameter (id);
        if (p == nullptr)
            return "no parameter \"" + id + "\" (see --list-params)";
        float value = 0.0f;
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p); c != nullptr && ! text.containsOnly ("0123456789.-"))
        {
            const int index = c->choices.indexOf (text, true);
            if (index < 0)
                return "\"" + text + "\" isn't one of " + id + "'s choices: " + c->choices.joinIntoString (", ");
            value = (float) index;
        }
        else if (text.equalsIgnoreCase ("on") || text.equalsIgnoreCase ("true"))
            value = 1.0f;
        else if (text.equalsIgnoreCase ("off") || text.equalsIgnoreCase ("false"))
            value = 0.0f;
        else if (text.containsOnly ("0123456789.-") && text.isNotEmpty())
            value = text.getFloatValue();
        else
            return "\"" + text + "\" isn't a number for " + id;
        const auto& range = p->getNormalisableRange();
        if (value < range.start - 1.0e-4f || value > range.end + 1.0e-4f)
            return id + " is " + juce::String (range.start) + " to " + juce::String (range.end) + ", not " + text;
        p->setValueNotifyingHost (range.convertTo0to1 (value));
        return {};
    }

    struct Level
    {
        double peakDb = -200.0, rmsDb = -200.0;
    };

    Level levelOf (const juce::AudioBuffer<float>& b, int start, int count)
    {
        double peak = 0.0, sum = 0.0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            const float* d = b.getReadPointer (ch);
            for (int i = start; i < start + count; ++i)
            {
                peak = std::max (peak, (double) std::abs (d[i]));
                sum += (double) d[i] * d[i];
            }
        }
        const double n = (double) std::max (1, count * b.getNumChannels());
        auto db = [] (double v) { return v > 1.0e-10 ? 20.0 * std::log10 (v) : -200.0; };
        return { db (peak), db (std::sqrt (sum / n)) };
    }

    juce::var levelJson (const Level& l)
    {
        auto* o = new juce::DynamicObject();
        auto r = [] (double v) { return std::round (v * 100.0) / 100.0; };
        o->setProperty ("peakDb", r (l.peakDb));
        o->setProperty ("rmsDb", r (l.rmsDb));
        return juce::var (o);
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add (juce::String::fromUTF8 (argv[i]));

    StubProcessor stub;
    auto& apvts = stub.apvts;
    morass::PresetManager pm (stub, apvts);

    if (args.contains ("--list-params"))
    {
        std::cout << juce::JSON::toString (paramsJson (apvts)) << '\n';
        return 0;
    }
    if (args.contains ("--list-presets"))
    {
        std::cout << juce::JSON::toString (presetsJson (pm)) << '\n';
        return 0;
    }

    juce::String inPath, outPath, preset;
    juce::StringArray sets;
    double tailSec = 2.0;
    for (int i = 0; i < args.size(); ++i)
    {
        const auto& a = args[i];
        const bool hasNext = i + 1 < args.size();
        if (a == "--in" && hasNext) inPath = args[++i];
        else if (a == "--out" && hasNext) outPath = args[++i];
        else if (a == "--preset" && hasNext) preset = args[++i];
        else if (a == "--set" && hasNext) sets.add (args[++i]);
        else if (a == "--tail" && hasNext) tailSec = juce::jlimit (0.0, 30.0, args[++i].getDoubleValue());
        else
            return fail ("unknown or incomplete option \"" + a + "\". Use --list-params, --list-presets, or --in <wav> --out <wav> [--preset <name>] [--set id=value]... [--tail <sec>]", 2);
    }
    if (inPath.isEmpty() || outPath.isEmpty())
        return fail ("--in and --out are both needed to render", 2);

    // The preset first (it resets everything it doesn't name), then each change.
    if (preset.isNotEmpty())
    {
        if (! pm.getAllPresetNames().contains (preset))
            return fail ("no preset \"" + preset + "\" (see --list-presets)");
        pm.loadPreset (preset);
    }
    for (const auto& s : sets)
    {
        const int eq = s.indexOfChar ('=');
        if (eq <= 0)
            return fail ("--set takes id=value, not \"" + s + "\"", 2);
        if (auto problem = setPlain (apvts, s.substring (0, eq).trim(), s.substring (eq + 1).trim()); problem.isNotEmpty())
            return fail (problem);
    }

    double sr = 48000.0;
    juce::AudioBuffer<float> input;
    if (inPath == "@tone")
    {
        // A two-second sung-like test signal (a vibrato sawtooth with breath noise),
        // so the tests and a quick check need no file.
        input.setSize (1, (int) (2.0 * sr));
        juce::Random rng (0x6d6f7261);
        double phase = 0.0;
        for (int i = 0; i < input.getNumSamples(); ++i)
        {
            const double f = 220.0 * std::pow (2.0, 0.3 / 12.0 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * i / sr));
            phase = std::fmod (phase + f / sr, 1.0);
            input.setSample (0, i, (float) (0.3 * (2.0 * phase - 1.0) + 0.02 * (rng.nextFloat() * 2.0f - 1.0f)));
        }
    }
    else
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        const juce::File inFile = juce::File::getCurrentWorkingDirectory().getChildFile (inPath);
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (inFile));
        if (reader == nullptr)
            return fail ("can't read " + inFile.getFullPathName());
        if (reader->lengthInSamples > (juce::int64) reader->sampleRate * 60 * 20)
            return fail ("the input is over 20 minutes long");
        sr = reader->sampleRate;
        input.setSize (juce::jmax (1, (int) reader->numChannels), (int) reader->lengthInSamples);
        reader->read (&input, 0, input.getNumSamples(), 0, true, true);
    }
    const int inLen = input.getNumSamples();

    constexpr int block = 512;
    morass::VocalChain chain;
    chain.prepare ({ sr, (juce::uint32) block, 2 });
    chain.setSettings (morass::chainSettingsFrom (apvts));
    const int latency = chain.getLatencySamples();
    const int tail = (int) (tailSec * sr);
    const int total = inLen + latency + tail;

    // Two channels through the chain; a mono take feeds both.
    juce::AudioBuffer<float> work (2, total);
    work.clear();
    for (int ch = 0; ch < 2; ++ch)
        work.copyFrom (ch, 0, input, juce::jmin (ch, input.getNumChannels() - 1), 0, inLen);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        juce::dsp::AudioBlock<float> b (work.getArrayOfWritePointers(), 2, (size_t) pos, (size_t) n);
        chain.process (b);
    }

    const int outLen = inLen + tail;
    juce::AudioBuffer<float> out (2, outLen);
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom (ch, 0, work, ch, latency, outLen);

    const juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile (outPath);
    outFile.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (outFile.createOutputStream());
    if (stream == nullptr)
        return fail ("can't write " + outFile.getFullPathName());
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0));
    if (writer == nullptr)
        return fail ("can't write a WAV at " + juce::String (sr) + " Hz");
    stream.release();
    writer->writeFromAudioSampleBuffer (out, 0, outLen);
    writer.reset();

    auto* summary = new juce::DynamicObject();
    summary->setProperty ("out", outFile.getFullPathName());
    summary->setProperty ("preset", preset.isNotEmpty() ? juce::var (preset) : juce::var());
    juce::Array<juce::var> changed;
    for (const auto& s : sets)
        changed.add (s);
    summary->setProperty ("set", changed);
    summary->setProperty ("sampleRate", sr);
    summary->setProperty ("seconds", std::round ((double) outLen / sr * 100.0) / 100.0);
    summary->setProperty ("latencySamples", latency);
    summary->setProperty ("input", levelJson (levelOf (input, 0, inLen)));
    summary->setProperty ("output", levelJson (levelOf (out, 0, outLen)));
    std::cout << juce::JSON::toString (juce::var (summary), true) << '\n';
    return 0;
}

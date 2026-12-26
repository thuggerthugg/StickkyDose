#include "PluginProcessor.h"
#include "PluginEditor.h"

StickkyDoseAudioProcessor::StickkyDoseAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout StickkyDoseAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("dose", "Dose", 0.0f, 1.0f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("low_cut", "Low Cut", 20.0f, 400.0f, 110.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("drive", "Drive", 0.0f, 1.0f, 0.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 0.0f, 1.0f, 0.95f));
    return { p.begin(), p.end() };
}

bool StickkyDoseAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void StickkyDoseAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) getTotalNumOutputChannels() };
    chain.get<0>().getProcessor().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 110.0f);
    chain.get<3>().functionToUse = [](float x) { return std::tanh(x); };
    chain.prepare(spec);
}

void StickkyDoseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    juce::AudioBuffer<float> dry; dry.makeCopyOf(buffer);
    const float dose = apvts.getRawParameterValue("dose")->load();
    const float lowCut = apvts.getRawParameterValue("low_cut")->load();
    const float drive = apvts.getRawParameterValue("drive")->load();
    const float mix = apvts.getRawParameterValue("mix")->load();

    chain.get<0>().getProcessor().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, lowCut);
    chain.get<1>().setGainLinear(1.0f + drive * 3.0f);
    chain.get<2>().setThreshold(-14.0f - (1.0f - dose) * 16.0f);
    chain.get<2>().setRatio(2.0f + dose * 6.0f);
    chain.get<4>().setGainLinear(1.0f / (1.0f + drive * 1.2f));

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    chain.process(ctx);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* w = buffer.getWritePointer(ch);
        const auto* d = dry.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) w[i] = d[i] * (1.0f - mix) + w[i] * mix;
    }
}

juce::AudioProcessorEditor* StickkyDoseAudioProcessor::createEditor() {
    return new StickkyDoseAudioProcessorEditor(*this);
}

void StickkyDoseAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto xml = apvts.copyState().createXml();
    copyXmlToBinary(*xml, destData);
}

void StickkyDoseAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StickkyDoseAudioProcessor(); }

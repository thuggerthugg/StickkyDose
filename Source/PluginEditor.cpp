#include "PluginEditor.h"
#include "BinaryData.h"

StickkyDoseAudioProcessorEditor::StickkyDoseAudioProcessorEditor(StickkyDoseAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      browser(juce::WebBrowserComponent::Options{}
          .withNativeIntegrationEnabled()
          .withResourceProvider([](const juce::String& url) -> std::optional<juce::WebBrowserComponent::Resource> {
              if (url == "/" || url.endsWith("index.html")) {
                  const char* data = BinaryData::index_html;
                  const size_t size = static_cast<size_t>(BinaryData::index_htmlSize);
                  std::vector<std::byte> bytes(size);
                  std::memcpy(bytes.data(), data, size);
                  return juce::WebBrowserComponent::Resource { std::move(bytes), "text/html" };
              }
              return std::nullopt;
          })) {
    setSize(960, 560);
    addAndMakeVisible(browser);
    browser.goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
}

void StickkyDoseAudioProcessorEditor::resized() {
    browser.setBounds(getLocalBounds());
}

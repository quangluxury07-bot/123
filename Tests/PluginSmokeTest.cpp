#include <JuceHeader.h>

// Exported by PluginProcessor.cpp in this smoke-test executable.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    try
    {
        std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
        if (processor == nullptr)
            return 10;

        processor->prepareToPlay(44100.0, 512);

        std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
        if (editor == nullptr)
            return 11;

        editor->setVisible(true);
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            mm->runDispatchLoopUntil(150);
        editor->setVisible(false);
        editor.reset();

        juce::MemoryBlock state;
        processor->getStateInformation(state);
        if (state.isEmpty())
            return 12;
        processor->setStateInformation(state.getData(), (int) state.getSize());

        processor->releaseResources();
        return 0;
    }
    catch (...)
    {
        return 20;
    }
}

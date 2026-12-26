#pragma once

#include "PanelEditor.h"
#include "PluginProcessor.h"

// m202's GUI: the shared panel, minimal white on black, mostly faders.
juce::AudioProcessorEditor* createM202Editor (M202Processor&);

/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DOEDEL) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/DOEDEL/Presets (they stay through every update). VOLUME and MPE are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("DOEDEL").getChildFile("Presets");
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".doedel"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.doedel")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(DoedelProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("DOEDEL"); x.setAttribute("format", 1);
    for (int i = 0; i < ddp::NPARAM; i++) if (ddp::ofTheSound(i)) x.setAttribute(ddp::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); return n;
}
inline bool load(DoedelProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("DOEDEL")) return false;
    float w[ddp::NPARAM]{}; for (int i = 0; i < ddp::NPARAM; i++) if (ddp::ofTheSound(i)) { double v = x->getDoubleAttribute(ddp::DEF[i].id, ddp::DEF[i].def); if (!std::isfinite(v)) v = ddp::DEF[i].def; w[i] = juce::jlimit(ddp::DEF[i].lo, ddp::DEF[i].hi, (float)v); }
    p.sound(w);
    p.setUserName(name); return true;
}
}

// SPDX-License-Identifier: GPL-3.0-or-later
//
// KPluginFactory entry point for the Neko Liquid Glass KWin effect.
// The effect itself is adapted from liquid-de/liquid-glass-kwin-effect-dock-demo.

#pragma once

#include "nekoLiquidGlassEffect.h"

#include <KPluginFactory>
#include <QObject>

namespace KWin
{

class NekoLiquidGlassFactory : public EffectPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID EffectPluginFactory_iid FILE "metadata.json")
    Q_INTERFACES(KPluginFactory)

public:
    NekoLiquidGlassFactory() = default;
    ~NekoLiquidGlassFactory() override = default;

    bool isSupported() const override
    {
        return NekoLiquidGlassEffect::supported();
    }

    bool enabledByDefault() const override { return true; }

    KWin::Effect *createEffect() const override
    {
        return new NekoLiquidGlassEffect();
    }
};

} // namespace KWin

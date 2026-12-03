/**
 * pipa-audio-rotation: keep the Xiaomi Pad 6 speaker stereo image matching the
 * screen orientation on the mainline kernel.
 *
 * The four aw88261 amplifiers (PL, PR, SL, SR) each play one TDM slot
 * (0 = left channel, 1 = right channel), chosen with the per-amp
 * "Amplifier XX Slot Select" ALSA control (kernel patch 0020). The kernel keeps
 * the selection and reapplies it at every stream start, so this service only
 * has to set the controls when the orientation changes.
 *
 * Kernel default layout: in landscape with the keyboard connector below the
 * screen, PR/SL are on the right and PL/SR on the left. In portrait the P pair
 * and the S pair are the two sides.
 *
 * License: WTFPL
 */
#include <alsa/asoundlib.h>
#include <QDebug>
#include <QGuiApplication>
#include <QScreen>

namespace {

const char *const CARD = "hw:0";

struct Layout {
    // Slot for PL, PR, SL, SR: 0 = left channel, 1 = right channel
    int pl, pr, sl, sr;
};

// Kernel default: landscape, keyboard connector below the screen.
const Layout LANDSCAPE          = {0, 1, 1, 0};
const Layout LANDSCAPE_INVERTED = {1, 0, 0, 1};
const Layout PORTRAIT           = {0, 0, 1, 1};
const Layout PORTRAIT_INVERTED  = {1, 1, 0, 0};

bool setSlot(snd_ctl_t *ctl, const char *amp, int slot)
{
    char name[64];
    snprintf(name, sizeof(name), "Amplifier %s Slot Select", amp);

    snd_ctl_elem_value_t *value;
    snd_ctl_elem_value_alloca(&value);
    snd_ctl_elem_value_set_interface(value, SND_CTL_ELEM_IFACE_MIXER);
    snd_ctl_elem_value_set_name(value, name);
    snd_ctl_elem_value_set_integer(value, 0, slot);

    int err = snd_ctl_elem_write(ctl, value);
    if (err < 0) {
        qWarning() << "Cannot set" << name << ":" << snd_strerror(err);
        return false;
    }
    return true;
}

void applyLayout(const Layout &layout)
{
    snd_ctl_t *ctl = nullptr;
    int err = snd_ctl_open(&ctl, CARD, 0);
    if (err < 0) {
        qWarning() << "Cannot open" << CARD << ":" << snd_strerror(err);
        return;
    }

    setSlot(ctl, "PL", layout.pl);
    setSlot(ctl, "PR", layout.pr);
    setSlot(ctl, "SL", layout.sl);
    setSlot(ctl, "SR", layout.sr);

    snd_ctl_close(ctl);
}

void changeOrientation(Qt::ScreenOrientation orientation)
{
    switch (orientation) {
    case Qt::PrimaryOrientation:
    case Qt::PortraitOrientation:
        applyLayout(PORTRAIT);
        break;
    case Qt::InvertedPortraitOrientation:
        applyLayout(PORTRAIT_INVERTED);
        break;
    case Qt::LandscapeOrientation:
        applyLayout(LANDSCAPE);
        break;
    case Qt::InvertedLandscapeOrientation:
        applyLayout(LANDSCAPE_INVERTED);
        break;
    }
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QScreen *screen = app.primaryScreen();
    screen->setOrientationUpdateMask(
        Qt::PortraitOrientation |
        Qt::LandscapeOrientation |
        Qt::InvertedPortraitOrientation |
        Qt::InvertedLandscapeOrientation
    );

    changeOrientation(screen->orientation());
    QObject::connect(screen, &QScreen::orientationChanged, changeOrientation);

    return app.exec();
}

# Notices

Live Chat Overlay (core overlays, Live Chat Studio, Python broker, scripts and
documentation) is licensed under the MIT License; see `LICENSE`.

The optional native OBS Studio source plugin in `src/obs/` links against
`libobs`, which is distributed under the GNU General Public License v2.0 or
later. The plugin source and any binary built from it are therefore distributed
under **GPL-2.0-or-later**. The full GPL v2 text is in `LICENSES/GPL-2.0.txt`.
The shared-memory layout header `src/obs/obs_shm.h` is also used by the MIT
overlay processes and remains available under MIT for that purpose.

OBS Studio is a trademark of Wizards of OBS LLC. This project is not affiliated
with or endorsed by OBS.

## Platform endpoints

The Python broker reads public chat web endpoints for YouTube Live, Twitch and
Kick. Those endpoints are not official stable APIs and may change without
notice. No platform credentials or API keys are stored by this project.

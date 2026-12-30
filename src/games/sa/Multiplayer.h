// Whether the game runs under SA-MP (San Andreas Multiplayer), whose client is a library inside the game.
//
// SA-MP starts a world of its own, connects it to a server and keeps no saves. So there the mod leaves the start of the
// game alone and offers no page for saves. The pause menu, the settings and the 3D map stay. The map has no fog, and
// instead of the gangs of the story it shows the zones of the server.

#pragma once

namespace parallax::sa::multiplayer
{
    bool IsActive();
}

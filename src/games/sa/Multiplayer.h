// Whether the game runs under SA-MP (San Andreas Multiplayer), whose client is a library inside the game.
//
// SA-MP starts a world of its own, connects it to a server and keeps no saves. So there the mod leaves the start of the
// game alone and offers no page for saves. The pause menu, the settings and the 3D map stay. What the map takes from
// the story, the fog and the territories of the gangs, means nothing on a server.

#pragma once

namespace parallax::sa::multiplayer
{
    bool IsActive();
}

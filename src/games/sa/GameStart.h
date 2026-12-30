// Starting, saving and leaving the game from the mod's own screens, through the same paths the stock menu uses:
// to start, the menu only sets a few flags, and the game's main loop then restarts into the chosen world.

#pragma once

namespace parallax::sa::game_start
{
    // Loads a save slot (1-8), as the stock Load Game does. Returns false, and changes nothing, if the
    // slot is empty or the save is damaged.
    bool LoadSave(int slot);

    // Saves the game into a slot (1-8), over the save that is in it, as the stock Save Game does. Returns false if the
    // game couldn't write the file.
    bool SaveGame(int slot);

    // Starts a new game, as the stock New Game does.
    void StartNewGame();

    // Tells the game to leave the menu and build a new world: what the stock menu does first for New Game
    // and Load Game. Unlike the stock menu it keeps the radio station chosen in the settings, which the
    // game would replace with a random one.
    void PrepareNewWorld();

    // Closes the game, as the stock Quit Game does.
    void QuitToDesktop();
}

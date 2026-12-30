// The texts that the game shows while playing: what people say, what a mission asks for, and its help. They have marks in
// them, such as ~r~ for red and ~k~~PED_SPRINT~ for the key of an action. Here such a text becomes a paragraph with
// colored words and pictures of the keys, or of the buttons while the player uses a gamepad.

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/Gamepad.h"
#include "core/render/Color.h"
#include "core/render/Painter.h"

namespace parallax::sa::game_text
{
    // A word, or a key that is drawn as a picture.
    struct Word
    {
        std::string text; // UTF-8
        render::Color color = render::colors::kWhite;
        int action = -1; // e_ControllerAction: the key of this action
        gamepad::Button button = gamepad::Button::None;
        bool spaceBefore = false;
        bool lineBefore = false;
    };

    // Takes a text as the game has it, in its own letters.
    std::vector<Word> Parse(std::string_view text);

    // A text broken into lines.
    class Paragraph
    {
    public:
        Paragraph(const render::Painter& painter, std::vector<Word> words, float size, float lineHeight, float width);

        float Height() const;

        // `topLeft` is the corner of the first line, not of its letters.
        void Draw(render::Painter& painter, render::Vec2 topLeft, float opacity) const;

    private:
        struct Place
        {
            float x = 0.0f;
            int line = 0;
        };

        std::vector<Word> words_;
        std::vector<Place> places_; // of the words
        float size_;
        float lineHeight_;
        int lines_ = 1;
    };
}

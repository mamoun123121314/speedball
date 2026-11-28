#include "audio/playback.hpp"
#include "audio/playlist.hpp"
#include "app/game_layer.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_mixer.h>
#include <gtest/gtest.h>
#include <set>

namespace speedball {
namespace {
TEST(Audio, RoutesMatchEventsAndStartsFinalMusicWhenTheBannerAppears)
{
    EXPECT_EQ(sound_for(EventKind::Jump), Sound::Jump);
    EXPECT_EQ(sound_for(EventKind::Impact), Sound::BallHit);
    EXPECT_EQ(sound_for(EventKind::Death), Sound::Death);
    EXPECT_FALSE(sound_for(EventKind::GoalCrossing));
    EXPECT_FALSE(sound_for(EventKind::Wrap));
    EXPECT_EQ(music_for(true, nullptr), Music::Title);
    EXPECT_EQ(music_for(false, nullptr), Music::Lobby);
    auto match = make_match(Mode::OneVsOne);
    EXPECT_EQ(music_for(false, &match), Music::Match);
    match.phase = Phase::Dissolving;
    match.winner = Side::Left;
    match.dissolve_remaining = final_message_ticks + 1;
    EXPECT_EQ(music_for(false, &match), Music::Match);
    --match.dissolve_remaining;
    EXPECT_EQ(music_for(false, &match), Music::GameOver);
    match.phase = Phase::GameOver;
    EXPECT_EQ(music_for(false, &match), Music::GameOver);
}

TEST(Audio, PlaylistUsesEveryTrackOnceAndChangesOrderEachCycle)
{
    ShuffleCycle shuffle(8, 42);
    std::vector<std::size_t> previous;
    for (int cycle = 0; cycle < 10; ++cycle) {
        std::vector<std::size_t> order;
        for (int i = 0; i < 8; ++i) {
            const auto track = shuffle.next();
            ASSERT_TRUE(track);
            EXPECT_LT(*track, 8u);
            order.push_back(*track);
        }
        EXPECT_EQ((std::set(order.begin(), order.end()).size()), 8u);
        if (!previous.empty()) {
            EXPECT_NE(order, previous);
            EXPECT_NE(order.front(), previous.back());
        }
        previous = order;
    }
}

TEST(Audio, EmptySingleAndTwoTrackPlaylists)
{
    ShuffleCycle empty(0, 42), single(1, 42), couple(2, 42);
    EXPECT_FALSE(empty.next());
    EXPECT_EQ(single.next(), 0u);
    EXPECT_EQ(single.next(), 0u);
    const auto first = couple.next(), second = couple.next();
    EXPECT_NE(first, second);
    EXPECT_EQ(couple.next(), second);
    EXPECT_EQ(couple.next(), first);
}

TEST(Audio, GameLayerOnlyPlaysJumpAfterAnAcceptedSimulationTick)
{
    std::vector<Sound> cues;
    Music track = Music::None;
    GameLayer game([&](Music music, std::span<const Sound> sounds) {
        track = music;
        cues.insert(cues.end(), sounds.begin(), sounds.end());
    });
    constexpr InputId first{InputKind::Keyboard, 0}, second{InputKind::Keyboard, 1};
    game.OnUpdate(.1f);
    EXPECT_EQ(track, Music::Title);
    game.on_input({first, LocalButton::Confirm});
    game.OnUpdate(.1f);
    EXPECT_EQ(track, Music::Lobby);
    for (int i = 0; i < 3; ++i) game.on_input({first, LocalButton::Confirm});
    game.on_input({second, LocalButton::Confirm});
    game.on_input({second, LocalButton::Right});
    game.on_input({second, LocalButton::Confirm});
    game.on_input({second, LocalButton::Confirm});
    game.on_input({first, LocalButton::Start});
    ASSERT_FALSE(game.setup_frame());
    game.on_input({first, LocalButton::Up});
    game.OnUpdate(0);
    EXPECT_EQ(track, Music::Match);
    EXPECT_TRUE(cues.empty());
    game.OnUpdate(.1f);
    game.OnUpdate(.1f);
    EXPECT_EQ(cues, std::vector{Sound::Jump});
    game.on_input({first, LocalButton::Start});
    game.on_input({first, LocalButton::Up});
    game.OnUpdate(.1f);
    EXPECT_EQ(cues, std::vector{Sound::Jump});
    EXPECT_EQ(track, Music::MatchPaused);
}

TEST(Audio, EveryPackagedMatchTrackCanStart)
{
    ASSERT_EQ(SDL_setenv("SDL_AUDIODRIVER", "dummy", 1), 0);
    SDL_SetMainReady();
    Playback audio(SPEEDBALL_TEST_AUDIO);
    const auto paths = find_match_tracks(std::filesystem::path(SPEEDBALL_TEST_AUDIO) / "music");
    ASSERT_FALSE(paths.empty());
    for (const auto& path : paths) {
        SCOPED_TRACE(path.string());
        const auto utf8 = path.u8string();
        const std::unique_ptr<Mix_Music, decltype(&Mix_FreeMusic)> track{
            Mix_LoadMUS(reinterpret_cast<const char*>(utf8.c_str())), Mix_FreeMusic};
        ASSERT_TRUE(track) << Mix_GetError();
        EXPECT_EQ(Mix_PlayMusic(track.get(), 0), 0) << Mix_GetError();
        Mix_HaltMusic();
    }
}

TEST(Audio, SuppliedFilesDecodeAndMusicDoesNotRestartDuringAnUnchangedScreen)
{
    ASSERT_EQ(SDL_setenv("SDL_AUDIODRIVER", "dummy", 1), 0);
    SDL_SetMainReady();
    Playback audio(SPEEDBALL_TEST_AUDIO);
    audio.update(Music::Title, {});
    ASSERT_EQ(Mix_PlayingMusic(), 1) << Mix_GetError();
    audio.update(Music::None, {});
    audio.update(Music::Lobby, {});
    ASSERT_EQ(Mix_PlayingMusic(), 1) << Mix_GetError();
    audio.update(Music::Match, {});
    ASSERT_EQ(Mix_PlayingMusic(), 1) << Mix_GetError();
    audio.update(Music::MatchPaused, {});
    EXPECT_EQ(Mix_PausedMusic(), 1);
    audio.update(Music::Match, {});
    EXPECT_EQ(Mix_PausedMusic(), 0);
    Mix_HaltMusic();
    audio.update(Music::Match, {});
    EXPECT_EQ(Mix_PlayingMusic(), 1);
    audio.update(Music::None, {});
    EXPECT_EQ(Mix_PlayingMusic(), 0);
    const std::array cues{Sound::Jump, Sound::BallHit, Sound::Death};
    audio.update(Music::GameOver, cues);
    ASSERT_EQ(Mix_PlayingMusic(), 1) << Mix_GetError();
    EXPECT_GE(Mix_Playing(-1), 3);
    Mix_HaltMusic();
    audio.update(Music::GameOver, {});
    EXPECT_EQ(Mix_PlayingMusic(), 0);
    audio.update(Music::Title, {});
    EXPECT_EQ(Mix_PlayingMusic(), 1);
}
}
}

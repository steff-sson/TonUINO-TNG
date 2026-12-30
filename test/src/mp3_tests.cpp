
#include <gtest/gtest.h>

#include <tonuino.hpp>
#include <mp3.hpp>

class mp3_test_fixture: public ::testing::Test {
public:
  mp3_test_fixture()
  : tonuino(Tonuino::getTonuino())
  , mp3(tonuino.getMp3())
  {
    mp3.reset_to_initial_state();
    mp3.clearAllQueue();
    folderSettings card = { 1, pmode_t::album, 0, 0 };
    tonuino.setMyFolder(card, true);
  }

  void execute_cycle() {
    mp3.loop();
  }

  // because mp3::OnPlayFinished() uses Tonuino::nextTrack() we have to use mp3 from Tonuino
  Tonuino& tonuino;
  Mp3&     mp3;
};


TEST_F(mp3_test_fixture, initial_state) {
  execute_cycle();
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_mp3) {
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_262_pling);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_262_pling));

  mp3.enqueueMp3FolderTrack(mp3Tracks::t_300_new_tag);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_300_new_tag));

  mp3.end_track();
  execute_cycle();
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_mp3_with_playafter) {
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_262_pling);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_262_pling));

  mp3.enqueueMp3FolderTrack(mp3Tracks::t_300_new_tag, true /*playAfter*/);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_262_pling));

  mp3.end_track();
  execute_cycle();
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_300_new_tag));

  mp3.end_track();
  execute_cycle();
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_folder_track) {
  mp3.enqueueTrack(1, 2);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 2);

  mp3.enqueueTrack(4, 5);
  execute_cycle();
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 4);
  EXPECT_EQ(mp3.df_folder_track, 5);

  mp3.end_track();
  execute_cycle();
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_folder_tracks) {
  mp3.enqueueTrack(1, 2, 12);
  execute_cycle();

  for (uint8_t t = 2; t <= 12; ++t) {
    EXPECT_TRUE(mp3.is_playing_folder());
    EXPECT_EQ(mp3.df_folder, 1);
    EXPECT_EQ(mp3.df_folder_track, t);
    mp3.end_track();
    execute_cycle();
    execute_cycle();
  }
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_folder_tracks_no_chrash) {
  mp3.enqueueTrack(1, 2, 255);
  execute_cycle();

  for (uint16_t t = 2; t <= 255; ++t) {
    EXPECT_TRUE(mp3.is_playing_folder());
    EXPECT_EQ(mp3.df_folder, 1);
    EXPECT_EQ(mp3.df_folder_track, t);
    mp3.end_track();
    execute_cycle();
    execute_cycle();
  }
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_folder_tracks_with_current) {
  mp3.enqueueTrack(1, 2, 12, 3);
  execute_cycle();

  for (uint8_t t = 2+3; t <= 12; ++t) {
    EXPECT_TRUE(mp3.is_playing_folder());
    EXPECT_EQ(mp3.df_folder, 1);
    EXPECT_EQ(mp3.df_folder_track, t);
    mp3.end_track();
    execute_cycle();
    execute_cycle();
  }
  EXPECT_TRUE(mp3.is_stopped());
}

TEST_F(mp3_test_fixture, enqueue_folder_tracks_and_jump) {
  mp3.enqueueTrack(1, 2, 12);
  execute_cycle();

  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 2);

  mp3.playNext(1, false);
  execute_cycle();
  execute_cycle();

  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 3);

  mp3.playNext(2, false);
  execute_cycle();
  execute_cycle();

  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 5);

  mp3.playPrevious();
  execute_cycle();
  execute_cycle();

  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 4);

  mp3.playPrevious(2);
  execute_cycle();
  execute_cycle();

  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder, 1);
  EXPECT_EQ(mp3.df_folder_track, 2);

  mp3.clearFolderQueue();
  mp3.end_track();
  execute_cycle();

  EXPECT_TRUE(mp3.is_stopped());
}


#ifdef MP3_RECOVER_STALLED_START
class mp3_stall_test_fixture: public mp3_test_fixture {
public:
  void wait(unsigned long ms) {
    for (unsigned long t = 0; t < ms; t += 50) {
      current_time += 50;
      execute_cycle();
    }
  }
  ~mp3_stall_test_fixture() {
    mp3.reset_to_initial_state();
    mp3.clearAllQueue();
  }
};

TEST_F(mp3_stall_test_fixture, slow_start_is_not_disturbed) {
  mp3.ignore_play_folder = true;
  mp3.enqueueTrack(1, 1, 5);
  wait(dfPlayer_stallTimeout - 1000);
  EXPECT_EQ(mp3.start_counter, 0);
  EXPECT_EQ(mp3.play_folder_counter, 1);
}

TEST_F(mp3_stall_test_fixture, start_revives_same_track) {
  mp3.enqueueTrack(1, 1, 5);
  wait(1000);
  EXPECT_TRUE(mp3.is_playing_folder());

  mp3.ignore_play_folder = true;
  mp3.end_track();
  wait(dfPlayer_stallTimeout - 1000);
  EXPECT_FALSE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.start_counter, 0);

  wait(2000);
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.start_counter, 1);
  EXPECT_EQ(mp3.play_folder_counter, 2);
  EXPECT_EQ(mp3.df_folder_track, 2);
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
}

TEST_F(mp3_stall_test_fixture, track_is_requested_again_if_start_does_not_help) {
  mp3.ignore_play_folder = true;
  mp3.ignore_start = true;
  mp3.enqueueTrack(1, 3, 5);
  wait(dfPlayer_stallTimeout + 1000);
  EXPECT_EQ(mp3.start_counter, 1);
  EXPECT_EQ(mp3.play_folder_counter, 1);
  wait(dfPlayer_stallTimeout);
  EXPECT_EQ(mp3.start_counter, 2);
  EXPECT_EQ(mp3.play_folder_counter, 1);

  mp3.ignore_play_folder = false;
  wait(dfPlayer_stallTimeout + 1000);
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.play_folder_counter, 2);
  EXPECT_EQ(mp3.df_folder_track, 3);
  EXPECT_EQ(mp3.getCurrentTrack(), 3);
}

TEST_F(mp3_stall_test_fixture, gives_up_and_next_track_rearms) {
  mp3.ignore_play_folder = true;
  mp3.ignore_start = true;
  mp3.enqueueTrack(1, 1, 5);
  wait(2 * dfPlayer_stallRetries * dfPlayer_stallTimeout);
  EXPECT_EQ(mp3.start_counter + mp3.play_folder_counter, 1 + dfPlayer_stallRetries);
  EXPECT_EQ(mp3.getCurrentTrack(), 1);

  mp3.ignore_start = false;
  mp3.playNext(1, false);
  wait(dfPlayer_stallTimeout + 1000);
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.df_folder_track, 2);
}

TEST_F(mp3_stall_test_fixture, pause_and_end_of_queue_stay_silent) {
  mp3.enqueueTrack(1, 1, 1);
  wait(1000);
  mp3.pause();
  wait(3 * dfPlayer_stallTimeout);
  EXPECT_FALSE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.start_counter, 0);

  mp3.start();
  wait(1000);
  EXPECT_TRUE(mp3.is_playing_folder());
  mp3.end_track();
  wait(3 * dfPlayer_stallTimeout);
  EXPECT_TRUE(mp3.is_stopped());
  EXPECT_EQ(mp3.start_counter, 1);
  EXPECT_EQ(mp3.play_folder_counter, 1);
}

TEST_F(mp3_stall_test_fixture, track_played_again_after_previous_advances) {
  Mp3Notify::ResetLastTrackFinished();
  mp3.enqueueTrack(1, 1, 5);
  wait(3000);
  mp3.end_track();
  wait(1000);
  EXPECT_EQ(mp3.df_folder_track, 2);

  mp3.playPrevious();
  wait(3000);
  EXPECT_EQ(mp3.df_folder_track, 1);
  mp3.end_track();
  wait(3000);
  EXPECT_EQ(mp3.df_folder_track, 2);
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
  EXPECT_TRUE(mp3.is_playing_folder());
  EXPECT_EQ(mp3.start_counter, 0);
}

TEST_F(mp3_stall_test_fixture, duplicate_track_end_does_not_skip) {
  Mp3Notify::ResetLastTrackFinished();
  mp3.enqueueTrack(1, 1, 5);
  wait(3000);
  Mp3Notify::OnPlayFinished(mp3, DfMp3_PlaySources_Sd, 6050);
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
  current_time += 50;
  Mp3Notify::OnPlayFinished(mp3, DfMp3_PlaySources_Sd, 6050);
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
  // the very same number much later is a real end
  wait(3000);
  Mp3Notify::OnPlayFinished(mp3, DfMp3_PlaySources_Sd, 6050);
  EXPECT_EQ(mp3.getCurrentTrack(), 3);
}

// =================== silent system sound
TEST_F(mp3_stall_test_fixture, silent_mp3_track_is_skipped) {
  mp3.ignore_play_mp3 = true;
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_262_pling);
  wait(dfPlayer_stallTimeout - 1000);
  EXPECT_TRUE(mp3.isPlayingMp3());
  wait(2000);
  EXPECT_FALSE(mp3.isPlayingMp3());
  EXPECT_EQ(mp3.start_counter, 0);
}

TEST_F(mp3_stall_test_fixture, silent_mp3_track_plays_queued_one) {
  mp3.ignore_play_mp3 = true;
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_262_pling);
  execute_cycle();
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_300_new_tag, true /*playAfter*/);
  mp3.ignore_play_mp3 = false;
  wait(dfPlayer_stallTimeout + 1000);
  EXPECT_TRUE(mp3.is_playing_mp3());
  EXPECT_EQ(mp3.df_mp3_track, static_cast<uint16_t>(mp3Tracks::t_300_new_tag));
  mp3.end_track();
  wait(1000);
  EXPECT_FALSE(mp3.isPlayingMp3());
}

TEST_F(mp3_stall_test_fixture, mp3_track_gets_full_time_after_silent_folder_track) {
  mp3.ignore_play_folder = true;
  mp3.ignore_play_mp3 = true;
  mp3.enqueueTrack(1, 1, 5);
  wait(dfPlayer_stallTimeout - 500);
  mp3.enqueueMp3FolderTrack(mp3Tracks::t_262_pling);
  wait(6500); // slowest measured system sound: 6.3 s
  EXPECT_TRUE(mp3.isPlayingMp3());
}

// =================== previous restarts the current track
class mp3_previous_test_fixture: public mp3_stall_test_fixture {
public:
  void play_second_track(unsigned long audible) {
    Mp3Notify::ResetLastTrackFinished();
    mp3.enqueueTrack(1, 1, 20);
    wait(1000);
    mp3.end_track();
    execute_cycle(); // old track ends, busy pin still active, next track requested
    wait(audible);
    EXPECT_EQ(mp3.getCurrentTrack(), 2);
  }
};

TEST_F(mp3_previous_test_fixture, short_playing_goes_to_previous) {
  play_second_track(1000);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 1);
}

TEST_F(mp3_previous_test_fixture, long_playing_restarts_then_previous) {
  play_second_track(10000);
  const int before = mp3.play_folder_counter;
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
  EXPECT_EQ(mp3.play_folder_counter, before + 1);
  wait(1000);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 1);
}

TEST_F(mp3_previous_test_fixture, restarted_track_advances_at_end) {
  play_second_track(10000);
  mp3.playPrevious();
  wait(5000);
  mp3.end_track();
  wait(1000);
  EXPECT_EQ(mp3.getCurrentTrack(), 3);
  EXPECT_TRUE(mp3.is_playing_folder());
}

TEST_F(mp3_previous_test_fixture, loading_time_does_not_count) {
  play_second_track(1000);
  mp3.ignore_play_folder = true;
  mp3.end_track();
  wait(7000);
  EXPECT_EQ(mp3.getCurrentTrack(), 3);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
}

TEST_F(mp3_previous_test_fixture, pause_does_not_reset) {
  play_second_track(2500);
  mp3.pause();
  wait(500);
  mp3.start();
  wait(1500);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
}

TEST_F(mp3_previous_test_fixture, busy_pin_without_gap) {
  mp3.enqueueTrack(1, 1, 20);
  wait(5000);
  mp3.playNext(1, false); // mock keeps on playing without a gap
  wait(5000);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 2);
}

TEST_F(mp3_previous_test_fixture, first_track_and_multi_step_unchanged) {
  mp3.enqueueTrack(1, 1, 20);
  wait(5000);
  mp3.playPrevious();
  EXPECT_EQ(mp3.getCurrentTrack(), 1);
  mp3.jumpTo(14);
  wait(5000);
  mp3.playPrevious(10);
  EXPECT_EQ(mp3.getCurrentTrack(), 5);
}
#endif

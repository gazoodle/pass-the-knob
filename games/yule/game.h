// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

#include "questions.h"

namespace yule {

enum class Phase { lobby, briefing, stories, voting, reveal, finished };
enum class Role { spectator, truthful, bluffer };
enum class Verdict { none, right, wrong, bluffer };

class Game {
public:
    static constexpr int capacity = 12;
    Phase phase() const { return phase_; }
    int count() const { return count_; }
    // How many are playing the current round. Later joiners watch until the next one.
    int participants() const { return participants_; }
    int ready_in() const { return ready_in_; }
    int stuck_in() const { return stuck_in_; }
    int votes_in() const { return votes_in_; }
    const Question& question() const { return questions[question_]; }
    // Names are public at every phase: the table already knows who is sitting at it.
    std::string name(int seat) const {
        return seat < 0 || seat >= count_ ? "" : names_[seat];
    }

    // The transport keeps each stable seat private across reconnections.
    int join(const std::string& name) {
        if (name.empty() || name.size() > 32 || count_ == capacity ||
            phase_ == Phase::finished) return -1;
        names_[count_] = name;
        return count_++;
    }

    // The host selects a question. Firmware supplies a random seat and a random made-up story.
    // Starting again during the briefing deals the round afresh, for when someone has no story.
    bool start(unsigned question, int bluffer, unsigned lie = 0) {
        if ((phase_ != Phase::lobby && phase_ != Phase::briefing && phase_ != Phase::reveal) ||
            count_ < 3 || question >= questions.size() || bluffer < 0 ||
            bluffer >= count_ || lie >= lies_per_question) return false;
        participants_ = count_;
        question_ = question;
        bluffer_ = bluffer;
        lie_ = lie;
        votes_.fill(-1);
        ready_.fill(false);
        stuck_.fill(false);
        votes_in_ = ready_in_ = stuck_in_ = 0;
        phase_ = Phase::briefing;
        return true;
    }

    Role role(int seat) const {
        if ((phase_ != Phase::briefing && phase_ != Phase::stories && phase_ != Phase::voting) ||
            seat < 0 || seat >= participants_) return Role::spectator;
        return seat == bluffer_ ? Role::bluffer : Role::truthful;
    }

    // A made-up story to fall back on. Only the bluffer is ever given one.
    const char* backstory(int seat) const {
        return role(seat) == Role::bluffer ? question().lies[lie_] : "";
    }

    // Each player says when they have read their part. The host then begins the round.
    bool ready(int seat) {
        if (phase_ != Phase::briefing || seat < 0 || seat >= participants_ || ready_[seat]) return false;
        ready_[seat] = true;
        ++ready_in_;
        return true;
    }

    bool is_ready(int seat) const {
        return phase_ == Phase::briefing && seat >= 0 && seat < participants_ && ready_[seat];
    }

    // A player with no story for this question asks the host for another.
    bool stuck(int seat) {
        if (phase_ != Phase::briefing || seat < 0 || seat >= participants_ || stuck_[seat]) return false;
        stuck_[seat] = true;
        ++stuck_in_;
        return true;
    }

    // The host begins the stories, without waiting for everyone if a phone has gone away.
    // Firmware supplies a random seed, which fixes the order the players speak in.
    bool begin(unsigned seed = 0) {
        if (phase_ != Phase::briefing) return false;
        for (int seat = 0; seat < participants_; ++seat) order_[seat] = seat;
        for (int last = participants_ - 1; last > 0; --last) {
            seed = seed * 1664525u + 1013904223u;
            std::swap(order_[last], order_[(seed >> 16) % (last + 1)]);
        }
        turn_ = 0;
        phase_ = Phase::stories;
        return true;
    }

    // Whose turn it is to tell their story, and how many have gone before them.
    int speaker() const { return phase_ == Phase::stories ? order_[turn_] : -1; }
    int turn() const { return turn_; }

    // The host moves on to the next speaker. After the last one the vote opens.
    bool next() {
        if (phase_ != Phase::stories) return false;
        if (++turn_ == participants_) phase_ = Phase::voting;
        return true;
    }

    // The host steps back after a slip: to the speaker before, from the first speaker to the
    // briefing (with everyone's "ready" kept), or from the vote to the last speaker (with the
    // votes kept). There is no way back from the reveal, which shows the bluffer and scores.
    bool back() {
        if (phase_ == Phase::voting) {
            phase_ = Phase::stories;
            if (turn_ == participants_) --turn_;
        } else if (phase_ != Phase::stories) {
            return false;
        } else if (turn_ > 0) {
            --turn_;
        } else {
            phase_ = Phase::briefing;
        }
        return true;
    }

    // The host can also open the vote early.
    bool open_vote() {
        if (phase_ != Phase::stories) return false;
        phase_ = Phase::voting;
        return true;
    }

    bool vote(int seat, int suspect) {
        if (phase_ != Phase::voting || seat < 0 || seat >= participants_ ||
            suspect < 0 || suspect >= participants_ || seat == suspect ||
            votes_[seat] >= 0) return false;
        votes_[seat] = suspect;
        ++votes_in_;
        return true;
    }

    // Whether a player has voted, not who for. The table can see who is still dithering.
    bool has_voted(int seat) const {
        return phase_ == Phase::voting && seat >= 0 && seat < participants_ && votes_[seat] >= 0;
    }

    // The host can close a round if someone's phone has gone away.
    bool reveal() {
        if (phase_ != Phase::voting) return false;
        for (int seat = 0; seat < participants_; ++seat) {
            if (seat == bluffer_ || votes_[seat] < 0) continue;
            ++scores_[votes_[seat] == bluffer_ ? seat : bluffer_];
        }
        phase_ = Phase::reveal;
        return true;
    }

    std::string culprit() const {
        return phase_ == Phase::reveal ? names_[bluffer_] : "";
    }

    // How a player's vote turned out, once the bluffer is revealed. A spectator and a player
    // who didn't vote have no verdict.
    Verdict verdict(int seat) const {
        if (phase_ != Phase::reveal || seat < 0 || seat >= participants_) return Verdict::none;
        if (seat == bluffer_) return Verdict::bluffer;
        if (votes_[seat] < 0) return Verdict::none;
        return votes_[seat] == bluffer_ ? Verdict::right : Verdict::wrong;
    }

    // How many players the bluffer took in, which is what the bluffer scored this round.
    int fooled() const {
        int wrong = 0;
        for (int seat = 0; seat < participants_; ++seat) wrong += verdict(seat) == Verdict::wrong;
        return wrong;
    }

    bool finish() {
        if (phase_ != Phase::reveal) return false;
        phase_ = Phase::finished;
        return true;
    }

    // The running score, shown between rounds and at the end. During a round it would give
    // nothing away, but nothing needs it then.
    int score(int seat) const {
        if ((phase_ != Phase::reveal && phase_ != Phase::finished) || seat < 0 || seat >= count_) return -1;
        return scores_[seat];
    }

    // A new game for the same table: everyone keeps their seat and the scores start again.
    bool restart() {
        if (phase_ != Phase::finished) return false;
        scores_.fill(0);
        participants_ = 0;
        phase_ = Phase::lobby;
        return true;
    }

private:
    Phase phase_ = Phase::lobby;
    std::array<std::string, capacity> names_{};
    std::array<int, capacity> scores_{};
    std::array<int, capacity> votes_{};
    std::array<bool, capacity> ready_{};
    std::array<bool, capacity> stuck_{};
    std::array<int, capacity> order_{};
    int turn_ = 0;
    int count_ = 0;
    int participants_ = 0;
    int bluffer_ = -1;
    int votes_in_ = 0;
    int ready_in_ = 0;
    int stuck_in_ = 0;
    unsigned question_ = 0;
    unsigned lie_ = 0;
};

}  // namespace yule

// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "game.h"
#include <cassert>
#include <cstring>

int main() {
    yule::Game game;
    assert(game.join("Ash") == 0);
    assert(game.join("Bramble") == 1);
    assert(game.name(1) == "Bramble");
    assert(game.name(2).empty());
    assert(!game.start(0, 1));
    assert(game.join("Cedar") == 2);
    assert(!game.start(0, 1, yule::lies_per_question));
    assert(game.start(0, 1, 2));

    // The briefing: roles are dealt, only the bluffer gets a story, and nobody can vote yet.
    assert(game.phase() == yule::Phase::briefing);
    assert(game.participants() == 3);
    assert(game.role(1) == yule::Role::bluffer);
    assert(game.backstory(1) == yule::questions[0].lies[2]);
    assert(std::strlen(game.backstory(0)) == 0);
    assert(!game.open_vote());
    assert(game.join("Fern") == 3);
    assert(game.role(3) == yule::Role::spectator);
    assert(!game.ready(3));
    assert(game.ready(0));
    assert(!game.ready(0));
    assert(game.is_ready(0) && !game.is_ready(1));
    assert(game.stuck(2));
    assert(!game.stuck(2));
    assert(game.stuck_in() == 1);

    // Someone had no story, so the host deals again. Fern is in this time, and nobody is ready.
    assert(game.start(1, 0));
    assert(game.participants() == 4);
    assert(game.ready_in() == 0 && game.stuck_in() == 0);
    assert(game.role(0) == yule::Role::bluffer);
    // The host can begin without everyone.
    assert(game.ready(2));
    assert(game.begin());
    assert(!game.begin());
    assert(!game.ready(1));
    assert(game.phase() == yule::Phase::stories);
    assert(std::strlen(game.backstory(0)) > 0);

    assert(game.culprit().empty());
    assert(game.open_vote());
    assert(!game.vote(0, 0));
    assert(!game.has_voted(1));
    assert(game.vote(1, 0));
    assert(game.has_voted(1) && !game.has_voted(0));
    assert(!game.vote(1, 2));
    assert(game.vote(0, 1));
    assert(game.vote(2, 1));
    assert(game.votes_in() == 3);
    assert(game.verdict(1) == yule::Verdict::none && game.fooled() == 0);
    assert(game.reveal());
    assert(!game.reveal());
    assert(game.culprit() == "Ash");
    assert(game.verdict(0) == yule::Verdict::bluffer);
    assert(game.verdict(1) == yule::Verdict::right);
    assert(game.verdict(2) == yule::Verdict::wrong);
    assert(game.verdict(3) == yule::Verdict::none);  // Fern didn't vote.
    assert(game.fooled() == 1);
    assert(game.score(0) == 1 && game.score(1) == 1 && game.score(2) == 0);  // The leaderboard between rounds.
    assert(std::strlen(game.backstory(0)) == 0);

    // A second round. Everyone is ready, the host begins, and each player speaks once in an
    // order the seed fixes. The vote opens after the last of them.
    assert(game.start(1, 3));
    assert(game.role(3) == yule::Role::bluffer);
    assert(game.votes_in() == 0);
    for (int seat = 0; seat < 4; ++seat) assert(game.ready(seat));
    assert(game.ready_in() == 4 && game.phase() == yule::Phase::briefing);
    assert(game.speaker() == -1 && !game.next());
    assert(game.begin(7));
    bool spoke[4] = {};
    for (int turn = 0; turn < 4; ++turn) {
        assert(game.turn() == turn);
        const int speaker = game.speaker();
        assert(speaker >= 0 && speaker < 4 && !spoke[speaker]);
        spoke[speaker] = true;
        assert(game.phase() == yule::Phase::stories);
        assert(game.next());
    }
    assert(game.phase() == yule::Phase::voting);
    assert(game.speaker() == -1 && !game.open_vote());

    // The host can step back: from the vote to the last speaker, speaker by speaker, and from
    // the first speaker to the briefing. Votes and readiness survive it, and so does the order.
    assert(game.vote(0, 1));
    const int last = [&] { assert(game.back()); return game.speaker(); }();
    assert(game.phase() == yule::Phase::stories && game.turn() == 3 && spoke[last]);
    assert(game.back() && game.back() && game.back() && game.turn() == 0);
    const int first = game.speaker();
    assert(game.back() && game.phase() == yule::Phase::briefing);
    assert(game.is_ready(0) && game.ready_in() == 4);
    assert(!game.back());  // Nothing before the briefing to go back to.
    assert(game.begin(7) && game.speaker() == first);
    assert(game.next() && game.next() && game.next() && game.speaker() == last && game.next());
    assert(game.phase() == yule::Phase::voting && game.has_voted(0) && game.votes_in() == 1);
    assert(!game.vote(0, 2));
    assert(game.reveal());
    assert(!game.back());
    assert(!game.restart());
    assert(game.finish());
    assert(game.score(0) == 1);  // Ash bluffed in round one and Cedar guessed wrong.
    assert(game.score(1) == 1);  // Bramble guessed right.
    assert(game.score(2) == 0);
    assert(game.score(3) == 1);  // Fern bluffed in round two and Ash, whose vote survived going back, guessed wrong.
    assert(!game.start(0, 1));

    // A new game keeps the table and clears the scores.
    assert(game.restart());
    assert(game.phase() == yule::Phase::lobby);
    assert(game.count() == 4);
    assert(game.start(2, 1));
    assert(game.begin() && game.open_vote() && game.reveal() && game.finish());
    assert(game.score(0) == 0 && game.score(1) == 0);
}

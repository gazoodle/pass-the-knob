// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Choice, Context, Countdown, Dispute, Face, Field, GetReady, Leaderboard, People, Podium, Person, Raise, Said, Sure, Table, Turn, Vote } from 'kit';
import { worst } from './kit/worst.js';
import './specimen.css';

// The big screen's look is asked for in the address here, and not kept as a real big screen
// is (web/table.js), so looking at the specimen leaves a phone a phone.
// Two made-up times, made once: a countdown starts again whenever it is given a new one.
const times = [{ starts: 0, left: 95000, total: 180000 }, { starts: 0, left: 8000, total: 180000 }];

const big = new URLSearchParams(location.search).has('big');
document.documentElement.classList.toggle('big', big);

// The Get Ready is over the whole page, so it is shown when asked for: five seconds and "Go".
function ReadyTrial() {
  const [trial, setTrial] = useState({});
  const start = () => {
    setTrial({ time: { starts: 5000, left: 65000, total: 60000, ready: 5000 } });
    setTimeout(() => setTrial({ go: performance.now() }), 5000);
  };
  return (
    <>
      <button type="button" className="button second" onClick={start}>
        Show the Get Ready
      </button>
      <GetReady {...trial} />
    </>
  );
}

const everyone = worst.table.map((_, seat) => seat);
const Part = ({ title, children }) => (
  <section className="card">
    <p className="note">{title}</p>
    {children}
  </section>
);

createRoot(document.getElementById('root')).render(
  <Table.Provider value={worst}>
    <main className="page">
      <h1 className="headline">The kit</h1>
      <p className="note">
        The worst table: twelve seats, and names from one letter to sixteen. The page&rsquo;s shell, the go-ahead, the marshal&rsquo;s part and joining are on the console&rsquo;s page, at <a href="/?mock=marshal">/?mock=marshal</a> and the other names in web/src/mock.js. <a href={big ? '?' : '?big'}>{big ? 'As a phone' : 'As a big screen'}</a>
      </p>
      <div className="specimen">
        <Part title="The game's own words: a headline, an instruction, a quiet note">
          <h2 className="headline">Things in a kitchen</h2>
          <p className="instruction">Write an answer that starts with the letter on the knob.</p>
          <p className="note">Three minutes, and then the boxes can no longer be changed.</p>
        </Part>

        <Part title="A person: a chip. The name never wraps, and is cut with … to no fewer than four letters">
          {everyone.map(seat => (
            <div key={seat}>
              <Person seat={seat} />
            </div>
          ))}
          <div>
            <Person name="Whoever has it" />
          </div>
        </Part>

        <Part title="Who said what, and what became of it, with what can be said about it under">
          <Said who={7} words="A spatula" note={'\u2713 a point'} tone="good" />
          <Said who={8} words="A spatula that is also a fish slice and a toasting fork" mine note={'\u2717 not allowed'} tone="bad">
            <Raise onPress={() => {}}>Allow it after all?</Raise>
          </Said>
          <Said who={9} words="Sieve" note="the same as Wolfeschlegelste, Bartholomew Rex">
            <Raise onPress={() => {}}>Challenge</Raise>
            <Raise onPress={() => {}}>Same as mine</Raise>
          </Said>
          <Said who={0} words="" />
        </Part>

        <Part title="Where a game has got to, a countdown, and a box with its question and a hint">
          <Context round="Round 2 of 8" turn={2} doing="spins" points={14} />
          <Turn seat={9} passing />
          <Turn seat={8}>
            describes to <Person seat={7} />
          </Turn>
          <Countdown time={times[0]} />
          <Countdown time={times[1]} />
          <ReadyTrial />
          <Field label="3. Something in a kitchen" defaultValue="Apron" hint={'That doesn\u2019t start with B'} />
        </Part>

        <Part title="Something the table must decide">
          <Dispute>Is Priya&rsquo;s &ldquo;Sieve&rdquo; the same as Arthur&rsquo;s &ldquo;A sieve&rdquo;?</Dispute>
        </Part>

        <Part title="A vote of the table's, open for all to see: for a phone that votes, and for one that watches">
          <Vote votes={everyone.map(seat => [0, 1, -1, -1][seat % 4])} note="Bartholomew Rex doubts it." onVote={() => {}}>
            Will Priya&rsquo;s &ldquo;Bottle opener that also takes the tops off jars&rdquo; do?
          </Vote>
          <Vote votes={everyone.map(seat => (seat < 2 ? 1 : 0))} yes="Same" no="Different" note="Priya says so.">
            Is Priya&rsquo;s &ldquo;Sieve&rdquo; the same as Arthur&rsquo;s &ldquo;A sieve&rdquo;?
          </Vote>
        </Part>

        <Part title="What waits for someone pulses: at full strength for what is expected, gently for what may be done">
          <button type="button" className="button beckon">I&rsquo;m ready</button>
          <button type="button" className="button second wide beckon gentle">Challenge an answer</button>
        </Part>

        <Part title="People on one line: chips while they fit, and then faces alone">
          <People seats={[2, 4]} />
          <People seats={[8, 9, 10]} />
          <People seats={[0, 1, 2, 3]} />
          <People seats={[7, 8, 9, 10, 11, 5]} />
          <People seats={everyone} />
        </Part>

        <Part title="A face, as tall as 1.7 of the text it is in">
          <div>
            {everyone.map(seat => (
              <Face key={seat} seat={seat} />
            ))}
          </div>
          <div className="larger">
            <Face seat={1} /> <Face seat={8} /> <Face seat={6} />
          </div>
        </Part>

        <Part title="What a player put in: an answer, nothing, a choice, a box to type in">
          <div>
            <span className="said">Whisk</span> <span className="said">A wooden spoon</span> <span className="said nothing">nothing</span>
          </div>
          <div>
            <span className="said">Supercalifragilisticexpialidocious-and-then-some-more-letters-to-be-sure</span>
          </div>
          <Choice>Hazel is telling the truth</Choice>
          <Choice chosen>Rowan made it up, and this choice is long enough to need a second line on a phone</Choice>
          <Choice>
            <Person seat={8} />
          </Choice>
          <input className="field" placeholder="A thing in a kitchen" aria-label="An empty box" />
          <input className="field" defaultValue="Wok" aria-label="A filled box" />
        </Part>

        <Part title="A score: the same family, in numerals of equal width">
          <div>
            <span className="score">1280</span> points, <span className="score">7</span> this round
          </div>
        </Part>

        <Part title="Buttons: the one thing to press, another, one seldom wanted, and one that asks twice">
          <div className="row">
            <button type="button" className="button">
              I&rsquo;m ready
            </button>
            <button type="button" className="button second">
              Not ready after all
            </button>
            <button type="button" className="button plain">
              Remove it
            </button>
            <Sure sure="Sure? Take it back" onSure={() => {}}>
              Back a step
            </Sure>
          </div>
          <form className="row" onSubmit={event => event.preventDefault()}>
            <input className="field" placeholder="Your name" aria-label="A box beside a button" />
            <input className="field short" type="number" placeholder="Age" aria-label="A short box" />
            <button className="button">Join</button>
          </form>
          <p className="bad">That didn&rsquo;t work. The table is full, or won&rsquo;t have that name or that picture.</p>
        </Part>

        <Part title="A command chip, off and on: small and quiet, over a big screen (its Full)">
          <div className="row">
            <button type="button" className="command-chip">
              Full
            </button>
            <button type="button" className="command-chip on" aria-pressed="true">
              Full
            </button>
          </div>
        </Part>

        <Part title="Everyone at the table, with a note, and one whose page is closed">
          <People all seats={everyone} notes={['', '', '7']} />
        </Part>

        <Part title="A game's leaderboard, with your own row marked">
          <Leaderboard rows={worst.leaderboard.board} you={worst.you} />
        </Part>

        <Part title="A result: whoever won, and the rest">
          <Podium headline="Round 2" rows={worst.leaderboard.board} you={worst.you} />
        </Part>

        <Part title="A result with three level, one of them a pair, and one where nobody scored">
          <Podium headline="Round 3" rows={worst.leaderboard.board.map(row => ({ ...row, points: Math.min(row.points, 40) }))} you={worst.you} />
          <Podium headline="Round 4" rows={worst.leaderboard.board.map(row => ({ ...row, points: 0 }))} you={worst.you} />
        </Part>

        <Part title="The evening's leaderboard">
          <Leaderboard rows={worst.leaderboard.evening} you={worst.you} />
        </Part>
      </div>
    </main>
  </Table.Provider>,
);

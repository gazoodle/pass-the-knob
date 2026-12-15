// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
import { createRoot } from 'react-dom/client';
import { Face, Leaderboard, People, Person, Sure, Table } from 'kit';
import { worst } from './kit/worst.js';
import './specimen.css';

// The big screen's look is asked for in the address here, and not kept as a real big screen
// is (web/table.js), so looking at the specimen leaves a phone a phone.
const big = new URLSearchParams(location.search).has('big');
document.documentElement.classList.toggle('big', big);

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

        <Part title="A chip beside what they said, where there is little room">
          {[7, 8, 9].map(seat => (
            <div key={seat} className="beside">
              <Person seat={seat} />
              <span className="said">A spatula</span>
            </div>
          ))}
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
          <button type="button" className="choice" aria-pressed="false">
            Hazel is telling the truth
          </button>
          <button type="button" className="choice" aria-pressed="true">
            Rowan made it up, and this choice is long enough to need a second line on a phone
          </button>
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

        <Part title="Everyone at the table, with a note, and one whose page is closed">
          <People all seats={everyone} notes={['', '', '7']} />
        </Part>

        <Part title="A game's leaderboard, with your own row marked">
          <Leaderboard rows={worst.leaderboard.board} you={worst.you} />
        </Part>

        <Part title="The evening's leaderboard">
          <Leaderboard rows={worst.leaderboard.evening} you={worst.you} />
        </Part>
      </div>
    </main>
  </Table.Provider>,
);

// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Round the Houses on a phone and on a big screen (../../main.cpp says what each is told).
// The game is played on the knob, so this page is not needed to play a turn. Before the game
// it is where people choose their partners or sit out, and where the marshal pairs anyone who
// has no phone, sits out anyone who shouldn't be playing and says whether turns are
// adjudicated. During a turn it shows the room who is describing to whom, the time left,
// what the turn has scored and whether the skip is still there, with the scores under it. It
// never shows the word being described, except to whoever is adjudicating the turn, who has
// two buttons for it.
import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Context, Countdown, giver, Leaderboard, Page, People, Person, Sound, Sure, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// A phone's own choice of partner: everyone who is free, with what a press on them does, and
// then sitting out. Someone sitting out has only the way back in.
function Choose({ now, me, act }) {
  const { asked, partners } = now;
  const free = now.table.map((_, seat) => seat).filter(seat => seat !== me && partners[seat] < 0 && now.in[seat]);
  return (
    <section className="card">
      <h2 className="headline">Choose your partner</h2>
      <p className="note">If everyone has a partner the game is in pairs. If anyone hasn&rsquo;t, everyone plays for themselves, and takes a turn describing to each of the others.</p>
      {now.in[me] && free.length === 0 && <p className="instruction">Everyone else has a partner.</p>}
      {now.in[me] &&
        free.map(seat => {
          const asking = asked[me] === seat;
          const wanted = asked[seat] === me;
          return (
            <div className="beside" key={seat}>
              <Person seat={seat} />
              <button type="button" className={wanted ? 'button small' : 'button second small'} onClick={() => act.say(asking ? `split ${me}` : `ask ${seat}`)}>
                {wanted ? 'Say yes' : asking ? 'Take it back' : 'Ask'}
              </button>
            </div>
          );
        })}
      <button type="button" className="choice" aria-pressed={!now.in[me]} onClick={() => act.say(`out ${me} ${now.in[me] ? 1 : 0}`)}>
        {now.in[me] ? 'Sit this game out' : 'You are sitting this game out. Press to join in'}
      </button>
    </section>
  );
}

// Who is with whom before the game. The two in a pair, and the marshal, may split it.
function Pairs({ now, me, act }) {
  const seats = now.table.map((_, seat) => seat);
  const alone = seats.filter(seat => now.partners[seat] < 0 && now.in[seat]);
  if (now.pairs.length === 0 && alone.length === 0) return null;
  return (
    <section className="card">
      <h2 className="headline">Pairs</h2>
      {now.pairs.map(pair => {
        const mine = me >= 0 && (pair.one === me || pair.other === me);
        return (
          <div className="beside" key={pair.one}>
            <Person seat={pair.one} also={pair.other} name={`${now.table[pair.one]} & ${now.table[pair.other]}`} mine={mine} />
            {(mine || (me >= 0 && me === now.marshal)) && (
              <button type="button" className="button second small" onClick={() => act.say(`split ${mine ? me : pair.one}`)}>
                Split
              </button>
            )}
          </div>
        );
      })}
      {alone.length > 0 && (
        <>
          <p className="note">No partner yet</p>
          <People seats={alone} all />
        </>
      )}
    </section>
  );
}

// What only the marshal does before the game: pairs any two, which is how someone with no
// phone gets a partner, says whether turns are adjudicated, and sits anyone out.
function Marshalling({ now, act }) {
  const { table: names, partners } = now;
  const [one, setOne] = useState(0);
  const [other, setOther] = useState(1);
  const choose = (value, set, label) => (
    <select className="field" value={Math.min(value, names.length - 1)} aria-label={label} onChange={event => set(Number(event.target.value))}>
      {names.map((name, seat) => (
        <option key={seat} value={seat}>
          {partners[seat] < 0 ? name : `${name} (with ${names[partners[seat]]})`}
        </option>
      ))}
    </select>
  );
  return (
    <section className="card">
      <h2 className="headline">Pair two people</h2>
      <p className="note">You are the marshal, so you may pair anyone, which is how someone with no phone gets a partner.</p>
      <div className="row">
        {choose(one, setOne, 'One of the pair')}
        {choose(other, setOther, 'The other')}
        <button type="button" className="button" onClick={() => one !== other && act.say(`pair ${one} ${other}`)}>
          Pair them
        </button>
      </div>
      <button type="button" className="choice" aria-pressed={now.adjudicated} onClick={() => act.say(`adjudicate ${now.adjudicated ? 0 : 1}`)}>
        Someone who isn&rsquo;t in the turn adjudicates it, on their phone. Otherwise whoever describes says when a guess is right.
      </button>

      <h2 className="headline">Who is playing</h2>
      <p className="note">Sit out anyone who was seated by mistake or has gone home.</p>
      {names.map((_, seat) => (
        <div className="beside" key={seat}>
          <Person seat={seat} />
          <button type="button" className="button second small" onClick={() => act.say(`out ${seat} ${now.in[seat] ? 1 : 0}`)}>
            {now.in[seat] ? 'Sit out' : 'Bring back'}
          </button>
        </div>
      ))}
    </section>
  );
}

function Play({ now, act }) {
  const { phase, table: names } = now;
  const big = now.display;
  const me = big ? -1 : now.you;
  const marshal = me >= 0 && me === now.marshal;
  const pairing = phase === 'pairing';
  const playing = phase === 'playing';
  const describer = names[now.describer];
  const turn = ['passing', 'ready', 'playing'].includes(phase);
  const out = names.map((_, seat) => seat).filter(seat => !now.in[seat]);

  // What the game says of where it has got to: a headline, where it is not whose turn it is,
  // and an instruction.
  const mine =
    me < 0 ? ''
    : me === now.describer ? 'You are describing: the word is on the knob. Tap it for each one they get.'
    : me === now.guesser ? `You are guessing what ${describer} describes.`
    : me === now.adjudicator ? 'You are adjudicating. Press Right for each one they get, and the other button if the word is said.'
    : '';
  const judging = now.adjudicator >= 0 && me !== now.adjudicator ? ` ${names[now.adjudicator]} is adjudicating.` : '';
  const [head, note] = {
    pairing: ['', now.no_words ? 'This game’s words are missing from its pack.' : !now.can_start ? 'It takes three people to play.' : `${giver(now)} starts the game, ${now.solo ? 'each for themselves' : 'in pairs'}.`],
    passing: ['', ''],
    ready: ['', `They have ${now.seconds} seconds${now.easier ? ', with the easier words' : ''}, from a tap on the knob.`],
    playing: ['', (mine + judging).trim()],
    over: ['Time’s up', `${now.right} right. The last one was “${now.word}”. ${giver(now)} goes on.`],
    finished: ['Final scores', `${giver(now)} plays again.`],
  }[phase];

  return (
    <div className="describe">
      <Context round={turn || phase === 'over' ? `Round ${now.round}` : ''} />
      {playing && (
        <Countdown tick={big}>
          <span className="tally">
            <b>{now.right}</b> right
          </span>
        </Countdown>
      )}
      {turn && (
        <Turn seat={now.describer} passing={phase === 'passing'}>
          describes to <Person seat={now.guesser} mine={now.guesser === me} />
        </Turn>
      )}
      {phase === 'passing' && (
        <p className="instruction">
          {describer} describes to {names[now.guesser]}.
        </p>
      )}
      {head && <h2 className="headline">{head}</h2>}
      {note && <p className="instruction">{note}</p>}
      {playing && (
        <p className="note">
          {now.skip ? 'A skip left' : 'Skip used'}
          {now.fouls > 0 && ` · ${now.fouls} lost for saying it`}
        </p>
      )}

      {/* Whoever adjudicates is shown the word, and says what became of it. */}
      {playing && me >= 0 && me === now.adjudicator && (
        <section className="card judge">
          <p className="note">{now.kind}</p>
          <p className="word">{now.word}</p>
          <div className="row">
            <button type="button" className="button" onClick={() => act.say(`right ${now.number}`)}>
              Right
            </button>
            <button type="button" className="button second" onClick={() => act.say(`foul ${now.number}`)}>
              Said the word
            </button>
          </div>
        </section>
      )}
      {phase === 'over' && marshal && (
        <Sure sure="Sure? Finish the game" onSure={() => act.say('finish')}>
          Finish the game
        </Sure>
      )}

      {pairing && me >= 0 && now.partners[me] < 0 && <Choose now={now} me={me} act={act} />}
      {pairing && <Pairs now={now} me={me} act={act} />}
      {!pairing && (
        <section className="card">
          {phase !== 'finished' && <h2 className="headline">Scores</h2>}
          <Leaderboard rows={now.leaderboard.board} you={me} />
          {now.solo && phase !== 'finished' && <p className="note">Whoever describes scores the average of what the others get from them, when their round ends.</p>}
        </section>
      )}
      {out.length > 0 && (
        <>
          <p className="note">Sitting out</p>
          <People seats={out} all />
        </>
      )}
      {pairing && marshal && <Marshalling now={now} act={act} />}
      {big && phase !== 'finished' && <Sound />}
    </div>
  );
}

function RoundTheHouses() {
  const [state, act] = useTable('describe', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Round the Houses">
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<RoundTheHouses />);

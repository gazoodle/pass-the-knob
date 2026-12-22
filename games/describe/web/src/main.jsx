// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Round the Houses on a phone and on a big screen (../../main.cpp says what each is told).
// The game is played on the knob, so this page is not needed to play a turn. Before the game
// it is where people choose their partners or sit out, and where the marshal pairs anyone who
// has no phone, sits out anyone who shouldn't be playing and says whether turns are
// adjudicated. During a turn it shows the room who is describing to whom, the time left,
// what the turn has scored, the words guessed so far and whether the skip is still there,
// with the scores under it. The two in the turn have one card each and nothing to press, so
// that their phones are put down (owner, 2026-12-15). Everyone else with a seat has the word
// being described behind a button, covered again for each new word, so that a phone lying
// open beside whoever guesses gives nothing away. Whoever adjudicates has it open, with two
// buttons for it. A big screen never has it. Nobody is told a word that was skipped, or was
// showing when the time ran out, because it will come again.
//
// A big screen shows a turn as a stage (Stage): the two in it stand large in the middle, with
// the turn's score between them, each word spoken by whoever guessed it as it is got, and
// everyone else wandering below as they do in the lobby, where what they shout, think or
// nudge is a bubble (owner, 2026-12-16). Their phones have the box to say it from.
import { useEffect, useRef, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Choice, Context, Countdown, Floor, giver, Leaderboard, Nudge, Page, People, Person, Portrait, Shout, Sound, Sure, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// A phone's own choice of partner: everyone who is free, with what a press on them does, and
// then sitting out. Someone sitting out has only the way back in.
// Fewer than four can't be two pairs, so they are offered no partners (`couples`).
function Choose({ now, me, act, couples }) {
  const { asked, partners } = now;
  const free = now.table.map((_, seat) => seat).filter(seat => seat !== me && partners[seat] < 0 && now.in[seat]);
  const choosing = couples && now.in[me];
  return (
    <section className="card">
      {couples && <h2 className="headline">Choose your partner</h2>}
      {couples && <p className="note">If everyone has a partner the game is in pairs. If anyone hasn&rsquo;t, everyone plays for themselves, and takes a turn describing to each of the others.</p>}
      {choosing && free.length === 0 && <p className="instruction">Everyone else has a partner.</p>}
      {choosing &&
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
      <Choice chosen={!now.in[me]} onChoose={() => act.say(`out ${me} ${now.in[me] ? 1 : 0}`)}>
        {now.in[me] ? 'Sit this game out' : 'You are sitting this game out. Press to join in'}
      </Choice>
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
function Marshalling({ now, act, couples }) {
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
      {couples && (
        <>
          <h2 className="headline">Pair two people</h2>
          <p className="note">You are the marshal, so you may pair anyone, which is how someone with no phone gets a partner.</p>
          <div className="row">
            {choose(one, setOne, 'One of the pair')}
            {choose(other, setOther, 'The other')}
            <button type="button" className="button" onClick={() => one !== other && act.say(`pair ${one} ${other}`)}>
              Pair them
            </button>
          </div>
        </>
      )}
      <Choice chosen={now.adjudicated} onChoose={() => act.say(`adjudicate ${now.adjudicated ? 0 : 1}`)}>
        Someone who isn&rsquo;t in the turn adjudicates it, on their phone. Otherwise whoever describes says when a guess is right.
      </Choice>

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

// The word being described, for someone who is not in the turn: covered until they ask, and
// again for each new word, since Play gives this the word's number as its key.
function Secret({ now }) {
  const [open, setOpen] = useState(false);
  const { table: names } = now;
  return (
    <section className="card judge">
      {open && <p className="note">{now.kind}</p>}
      {open && <p className="word">{now.word}</p>}
      {open && <p className="note">Keep it from {names[now.guesser]}.</p>}
      <button type="button" className="button second" onClick={() => setOpen(!open)}>
        {open ? 'Cover it' : `See what ${names[now.describer]} is describing`}
      </button>
    </section>
  );
}

// Whether this phone is in the turn that is on or about to start, when it has one card and
// nothing to press.
const busy = now => !now.display && now.you >= 0 && ['ready', 'playing'].includes(now.phase) && [now.describer, now.guesser].includes(now.you);

// The other's name is their chip, which cuts a long one, and never in the words.
function InTurn({ now }) {
  const describing = now.you === now.describer;
  const started = now.phase === 'playing';
  return (
    <div className="describe">
      <section className="card listen">
        <h2 className="headline">{describing ? 'Take the knob' : 'Put your phone down'}</h2>
        <p className="instruction">{describing ? 'Describe what it shows to' : 'Listen to'}</p>
        <Person seat={describing ? now.guesser : now.describer} />
        <p className="instruction">
          {describing
            ? `without saying it. ${started ? 'Tap the knob for each one they get, and swipe it to skip one' : 'Tap the knob when they are ready'}.`
            : `who is ${started ? 'describing' : 'about to describe'} something to you.`}
        </p>
      </section>
    </div>
  );
}

// The words guessed in the turn.
const Got = ({ now }) =>
  now.got?.length > 0 && (
    <ul className="got">
      {now.got.map((word, at) => (
        <li key={at}>{word}</li>
      ))}
    </ul>
  );

// A turn on a big screen, from when the knob is theirs to its result.
const staged = now => now.display && ['ready', 'playing', 'over'].includes(now.phase);
function Stage({ now }) {
  const { phase, table: names } = now;
  const playing = phase === 'playing';
  const watching = names.map((_, seat) => seat).filter(seat => seat !== now.describer && seat !== now.guesser);

  // The word just guessed is what whoever guessed it says, for a moment.
  const count = now.got?.length ?? 0;
  const seen = useRef(count);
  const [said, setSaid] = useState('');
  useEffect(() => {
    const fresh = count > seen.current;
    seen.current = count;
    if (!fresh) return undefined;
    setSaid(now.got[count - 1]);
    const timer = setTimeout(() => setSaid(''), 2500);
    return () => clearTimeout(timer);
  }, [count]);

  return (
    <div className={`describe stage ${phase}`}>
      <Context round={`Round ${now.round}`} />
      {playing && <Countdown tick />}
      <div className="duo">
        <Portrait seat={now.describer} saying={playing ? { words: now.word ?? '…' } : undefined} />
        {phase === 'ready' ? (
          <p className="between">is about to describe to</p>
        ) : (
          <p className="between">
            {phase === 'over' && <span>Time&rsquo;s up</span>}
            {/* Made again at each point, so that it pulses. The keys say which number each
                is: with the number alone, one right and one skipped were the same key, and
                the score was left drawn many times over (on the knob, 2026-12-16). */}
            <b key={`right ${now.right}`}>{now.right}</b>
            <span>right</span>
            {/* So the table can see who swipes (owner, 2026-12-16). */}
            {now.skipped > 0 && <small key={`skipped ${now.skipped}`}>{now.skipped} skipped</small>}
          </p>
        )}
        <Portrait seat={now.guesser} saying={said ? { words: `${said}!` } : playing ? { words: '?', think: true } : undefined} />
      </div>
      <Got now={now} />
      {phase === 'over' && now.next !== now.describer && <Turn seat={now.next} passing />}
      {phase === 'over' ? (
        <section className="card">
          <h2 className="headline">Scores</h2>
          <Leaderboard rows={now.leaderboard.board} you={-1} />
        </section>
      ) : (
        <Floor seats={watching} />
      )}
      {phase !== 'over' && <Sound />}
    </div>
  );
}

function Play({ now, act }) {
  if (now.shared) {
    return (
      <div className="describe">
        <h2>{now.phase === 'ready' ? 'Listen for clues' : now.phase === 'over' ? 'Time’s up' : 'Guess the word'}</h2>
        {now.phase !== 'ready' && <p>{now.right} right this turn</p>}
        <p>Team total {now.total}</p>
      </div>
    );
  }
  if (busy(now)) return <InTurn now={now} />;
  if (staged(now)) return <Stage now={now} />;

  const { phase, table: names } = now;
  const big = now.display;
  const me = big ? -1 : now.you;
  const marshal = me >= 0 && me === now.marshal;
  const pairing = phase === 'pairing';
  const playing = phase === 'playing';
  const describer = names[now.describer];
  const turn = ['passing', 'ready', 'playing'].includes(phase);
  const out = names.map((_, seat) => seat).filter(seat => !now.in[seat]);
  const count = now.in.filter(Boolean).length;
  const couples = count >= 4;

  // What the game says of where it has got to: a headline, where it is not whose turn it is,
  // and an instruction.
  const mine = me >= 0 && me === now.adjudicator ? 'You are adjudicating. Press Right for each one they get, and the other button if the word is said.' : '';
  const judging = now.adjudicator >= 0 && me !== now.adjudicator ? ` ${names[now.adjudicator]} is adjudicating.` : '';
  const [head, note] = {
    pairing: ['', now.no_words ? 'This game’s words are missing from its pack.' : !now.can_start ? 'It takes two people to play.' : `${giver(now)} starts the game, ${now.solo ? 'each for themselves' : 'in pairs'}.`],
    passing: ['', ''],
    ready: ['', `They have ${now.seconds} seconds${now.easier ? ', with the easier words' : ''}, from a tap on the knob.`],
    playing: ['', (mine + judging).trim()],
    over: ['Time’s up', `${now.right} right${now.skipped > 0 ? `, ${now.skipped} skipped` : ''}. ${now.next === now.describer ? `${describer} taps the knob to go on.` : `${names[now.next]} holds the knob’s glass to take it.`}`],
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
      {phase === 'over' && now.next !== now.describer && <Turn seat={now.next} passing />}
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
      {playing && now.fouls > 0 && <p className="note">{now.fouls} lost for saying it</p>}
      {(playing || phase === 'over') && <Got now={now} />}
      {playing && now.word && me !== now.adjudicator && <Secret key={now.number} now={now} />}
      {/* Those watching may barrack: a nudge for either of the two, and something for the
          big screen where there is one. */}
      {(playing || phase === 'ready') && me >= 0 && (
        <>
          <div className="row">
            <Nudge seat={now.describer} named />
            <Nudge seat={now.guesser} named />
          </div>
          <Shout />
        </>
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

      {pairing && me >= 0 && now.partners[me] < 0 && <Choose now={now} me={me} act={act} couples={couples} />}
      {pairing && couples && <Pairs now={now} me={me} act={act} />}
      {pairing && !couples && <People seats={names.map((_, seat) => seat).filter(seat => now.in[seat])} all />}
      {!pairing && (
        <section className="card">
          {phase !== 'finished' && <h2 className="headline">Scores</h2>}
          <Leaderboard rows={now.leaderboard.board} you={me} />
          {now.solo && phase !== 'finished' && <p className="note">{count > 2 ? 'Whoever describes scores the average of what the others get from them, when their round ends.' : 'Whoever guesses scores.'}</p>}
        </section>
      )}
      {out.length > 0 && (
        <>
          <p className="note">Sitting out</p>
          <People seats={out} all />
        </>
      )}
      {pairing && marshal && <Marshalling now={now} act={act} couples={couples} />}
      {big && phase !== 'finished' && <Sound />}
    </div>
  );
}

function RoundTheHouses() {
  const [state, act] = useTable('describe', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Round the Houses" alone={Boolean(now && busy(now))}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<RoundTheHouses />);

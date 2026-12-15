import { stopDisplay } from './api.js';
import Meter from './Meter.jsx';
import Tree from './Tree.jsx';
import './bigscreen.css';

// What a big screen shows: a television or an iPad the whole room can see (web/table.js). It
// has no seat, so the knob tells it only what a phone with no seat is told, which has nobody's
// part in it. It shows the lobby, how far the table has got and who it is waiting for, and the
// leaderboard. `question` and `scores` are the phone's own cards for those, handed over by App.
export default function BigScreen({ game, question, scores }) {
  return (
    <div className="big">
      <View game={game} question={question} scores={scores} />
      <button className="plain" onClick={stopDisplay}>
        Stop being the big screen
      </button>
    </div>
  );
}

function View({ game, question, scores }) {
  switch (game.phase) {
    case 'lobby':
      return (
        <div className="lobby">
          <Tree names={game.table} />
          <div>
            <Meter value={game.count} max={12} label="AT THE TABLE" />
            <p className="quiet">{game.count < 3 ? 'It takes three to play. Pass the knob on.' : 'Waiting for the quizmaster to pick a question.'}</p>
          </div>
        </div>
      );
    case 'briefing':
      return (
        <>
          {question}
          <Playing game={game} />
          <Meter value={game.readies} max={game.players} label="READY" />
          <Waiting game={game} doing="getting ready" />
        </>
      );
    case 'stories':
      return (
        <>
          {question}
          <section className="card turn">
            <p className="eyebrow">
              Story {game.turn + 1} of {game.players}
            </p>
            <h2>{game.speaker} is telling their story.</h2>
          </section>
          <Playing game={game} />
        </>
      );
    case 'voting':
      return (
        <>
          {question}
          <Meter value={game.votes} max={game.players} label="VOTES IN" />
          <Waiting game={game} doing="voting" />
        </>
      );
    case 'reveal':
      return (
        <>
          <section className="card verdict">
            <p className="eyebrow">The bluffer</p>
            <h2>It was {game.culprit}!</h2>
            <p className="result">{game.fooled ? `${game.fooled} of the other ${game.players - 1} fell for it.` : 'Nobody fell for it.'}</p>
          </section>
          {scores}
        </>
      );
    case 'finished':
      return scores;
    default:
      return null;
  }
}

// Who was dealt in, so someone with no phone can see they are not in this round.
const Playing = ({ game }) => (game.playing?.length ? <p className="card quiet">Playing this round: {game.playing.join(', ')}.</p> : null);

// Who the table is waiting for, by name. It says who has yet to vote, never how anyone voted.
function Waiting({ game, doing }) {
  const names = (game.waiting || []).map(slow => slow.name);
  return <p className="card waiting">{names.length ? `Waiting for ${names.join(', ')}.` : `Everyone has finished ${doing}.`}</p>;
}

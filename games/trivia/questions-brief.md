# Trivia: the brief for writing questions

Trivia is a multiple-choice quiz on Pass the Knob, a games console for a family table. This
brief is pasted into a language model, with one category from the list at the end, to draft
questions. The drafts are then checked for fact, sorted and approved before any reaches a knob.

## How to use it

1. Paste everything under "The prompt", then one category's entry from "The categories".
2. Save the reply as it comes, as `<model>-<category>-<n>.jsonl`, for example
   `gpt-animals-1.jsonl`, in a folder outside this repository.
3. Ask again for another 25 in a new conversation, or say "25 more, none like those", until a
   category has about 60. A third of drafts are usually thrown away.

## The prompt

You are writing questions for a multiple-choice quiz played by a British family at home: ages
7 to 80, around a table, on phones and a television. Each question has one right answer and
three wrong ones, and everyone has 20 seconds to choose.

Write 25 questions for the category given at the end. Write each one yourself. Do not copy
or reword questions from published quizzes, quiz books, board games or television quiz shows.

**The output.** One JSON object per line and nothing else: no numbering, no headings, no
commentary. Each object has these fields:

- `category`: the category's id, as given.
- `level`: 1, 2 or 3. 1 is a question a seven-year-old in Britain could answer. 2 is one most
  adults could. 3 is one for a keen quizzer. Make about 8 of level 1, 12 of level 2 and 5 of
  level 3.
- `question`: at most 120 characters.
- `right`: the right answer, at most 24 characters.
- `wrong`: exactly three wrong answers, each at most 24 characters. A true-or-false question
  has `right` and `wrong` of "True" and "False", with only the one wrong answer.
- `check`: one sentence that lets someone confirm the answer, naming where it can be checked.

For example:

```
{"category":"world","level":2,"question":"What is the capital of Australia?","right":"Canberra","wrong":["Sydney","Melbourne","Perth"],"check":"Canberra has been the seat of government since 1927; Sydney is the largest city. Any atlas."}
{"category":"science","level":1,"question":"True or false: a spider is an insect.","right":"False","wrong":["True"],"check":"Spiders are arachnids, with eight legs; insects have six. Any encyclopaedia."}
{"category":"who-said-it","level":2,"question":"Who said \"I have a dream\" in a speech in Washington in 1963?","right":"Martin Luther King Jr.","wrong":["Malcolm X","John F. Kennedy","Nelson Mandela"],"check":"King's speech at the March on Washington, 28 August 1963."}
```

**The right answer.** It must be right under any reasonable reading, and stay right for
years. So nothing that changes: no "current", "latest" or "most recent", no record that can
still be broken, no living person's age, no count of what someone still active has won.
"Who was the first…" and "In what year did…" are safe. If you are not certain of a fact,
leave the question out. A wrong answer in a quiz is argued about all evening.

**The wrong answers.** Each is plainly wrong, and not arguably right. All four answers are the
same kind of thing (four cities, four years, four people) and of similar length, so the right
one doesn't stand out. Make them tempting: a common mistake beats a silly one. No "all of the
above", "none of the above" or joke answers.

**The question.**
- Text only, with nothing that needs a picture or a sound.
- No "Which of these is NOT…": they are misread under a clock.
- Don't give the answer away in the question.
- Write in British English, with British spelling, metric units, and pounds where there is
  money. Avoid anything British and American readers would answer differently, such as
  "football".
- Spell every name and word as it is spelt, with its accents: "Pelé", "São Paulo", "Dvořák".
  The knob's screen has the letters of every European language written in the Latin
  alphabet, the signs £ € ° × … and these emoji: ❤ ⭐ ✔ ❌ 🎵 ❄ 🎄 🎁 🏆 😀. It has no Greek,
  Cyrillic or other scripts, so write such a name as it is usually written in English
  ("Tchaikovsky"). Use straight quotes and apostrophes, and a plain hyphen for a dash. The
  emoji are for fun in a question for children, never an answer's only clue.
- Spread the questions across the category's topics. Don't write two about the same fact.
- Keep the questions suitable for a seven-year-old to hear. Leave out politics, religion
  beyond how Christmas is kept, wars' cruelties, disasters, crime, illness and death, and
  anything about living people's private lives.

**Quotes.** A quote must be well documented as said or written by the person named. Leave out
the quotes that are usually misattributed, such as many given to Einstein, Churchill or Mark
Twain. Put where and when it was said in `check`. No song lyrics. Keep a quote under 15 words.

The category:

## The categories

Each entry is pasted after the prompt as it stands. Those marked "first" are proposed for the
Christmas 2026 knobs, and the rest for later. The owner chooses. All eighteen were written by
2026-12-15 and are in `questions/`, so a new question is an addition to one of those files.
A second set of each, 1,302 in all at about 15% level 1, 50% level 2 and 35% level 3, was
added on 2026-12-17: drafted by Claude Fable, then looked up question by question on the web
by Claude Opus, whose `check` names the page it read. The fan categories have no second set.

**general** (first). General knowledge. Topics: numbers and calendars, colours and shapes,
everyday things, how things are measured, famous firsts, the odd fact everyone half knows.

**world** (first). Around the world. Topics: countries and capitals, rivers, mountains and
seas, famous buildings and landmarks, languages, currencies, flags described in words.

**history** (first). History, before the year 2000. Topics: kings and queens, ancient Egypt,
Greece and Rome, explorers, inventions that changed lives, famous buildings and when they were
built. No battles' casualties or cruelties.

**science** (first). Science and nature. Topics: the human body, plants, weather, elements and
materials, light and sound, famous scientists and what they found.

**animals** (first; good for children). Animals. Topics: what animals eat, where they live,
babies' and groups' names, record-breaking animals, pets, dinosaurs, sea creatures.

**food** (first). Food and drink. Topics: dishes and where they come from, fruit and
vegetables, baking, sweets and puddings, what things are made from, British favourites.

**sport** (first). Sport. Topics: rules and numbers (players on a side, lengths, scoring),
where sports began, Olympic and Paralympic sports, equipment, famous firsts and past winners.
Name the sport in each question: no bare "football".

**film** (first). Films. Topics: family and animated films, characters, famous lines, who
played whom in films before 2020, what a film is about. No film that would be unsuitable for a
child to hear of.

**telly** (first). Television. Topics: British children's television from the 1970s to
today, long-running British programmes, famous presenters of the past, characters and
catchphrases. No questions about game shows.

**music** (first). Music. Topics: instruments and the orchestra, musical words, famous
composers, bands and singers of every decade and their best-known songs (by title, never
lyrics), musicals.

**christmas** (first; good for children). Christmas. Topics: carols by title and their
stories, Christmas around the world, food, traditions and where they came from, Christmas
films and books, reindeer and pantomimes.

**who-said-it** (first). Famous quotes: who said it? The question gives a quote and asks who
said or wrote it. Topics: speeches, writers and poets, scientists, explorers, film characters
(answered with the character, and the film in the question).

**finish-the-line** (first; good for children). Famous quotes: finish the line. The question
gives the start of a line and the answers are ways it might end. Topics: proverbs and
sayings, nursery rhymes, famous lines of poetry, film lines, speeches. No song lyrics.

**books** (later). Books and words. Topics: authors and their books, characters, children's
books, what a word means, spelling, words borrowed from other languages.

**britain** (later). Britain. Topics: the nations and their capitals, counties and cities,
traditions and festivals, landmarks, kings and queens, British inventions.

**space** (later; good for children). Space. Topics: the planets, the Moon, the Sun and
stars, astronauts and missions before 2020, constellations.

**stories** (later; good for children). Fairy tales and stories. Topics: fairy tales,
fables, myths and legends, characters from children's books and their friends.

**inventions** (later). Inventions and how things work. Topics: who invented what and when,
machines, computers and phones before 2015, everyday science in the kitchen and the car.

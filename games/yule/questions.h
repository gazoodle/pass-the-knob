// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#pragma once

#include <array>

namespace yule {

// Every question carries this many made-up stories. The bluffer is dealt one in case they
// can't invent their own on the spot.
inline constexpr int lies_per_question = 3;

struct Question {
    const char* title;   // Shown on the knob while choosing. Keep it to about twenty characters.
    const char* prompt;  // Read out by the quizmaster and shown on every phone.
    std::array<const char*, lies_per_question> lies;
};

// Things most people have a true story for. Text is plain ASCII, as the knob's font has no more.
inline constexpr std::array<Question, 24> questions{{
    {"The unwanted present", "What is the worst present you ever pretended to like?",
     {"A hand-knitted jumper two sizes too small from an aunt. You wore it to her house once and split a seam.",
      "A framed photo of the giver's own dog. You hung it in the loo until the day they visited.",
      "A second-hand exercise bike from the in-laws. It was a clothes horse for three years."}},
    {"Wrong turning", "Tell us about a time you ended up in the wrong place.",
     {"You sat through twenty minutes of a stranger's wedding before realising yours was at the church next door.",
      "You got off a sleeper train a stop early and spent the night in a station cafe in the wrong town.",
      "You turned up for an interview at the firm's old office, by then a carpet shop, and they made you tea."}},
    {"Caught out", "What excuse have you actually used for being late?",
     {"You said a swan was blocking the lane and wouldn't move. You had really gone back for your phone.",
      "You blamed a flat tyre, and then your boss walked past your perfectly good car.",
      "You claimed the clocks had changed. They had, but the weekend before."}},
    {"Kitchen incident", "What went wrong the last time you tried to impress someone with food?",
     {"You set light to the Christmas pudding and singed the paper hat your guest was wearing.",
      "You made a cheesecake with salt instead of sugar, and everyone politely ate a slice.",
      "You dropped the roast on the floor, rinsed it under the tap and served it without a word."}},
    {"The autograph", "Tell us about the nearest you ever got to someone famous.",
     {"You shared a lift with a newsreader and told them they looked taller on the telly.",
      "A TV chef borrowed your pen at an airport and never gave it back.",
      "You held a door for a footballer you didn't recognise, until your mate went pale."}},
    {"Lost property", "What is the strangest thing you have lost or found?",
     {"You found a set of false teeth in the glovebox of a hire car and handed them in at the desk.",
      "You left a tuba on a bus as a teenager, and got it back a week later with a note inside.",
      "You found a wedding ring on a beach and traced the owner through the engraving."}},
    {"Holiday disaster", "What went badly wrong on a holiday?",
     {"Your luggage went to another continent and you spent a week in clothes from a petrol station.",
      "You booked a hotel in a town of the right name in the wrong country.",
      "A monkey stole your sunglasses and you bought them back from a stallholder an hour later."}},
    {"School report", "What did you get into trouble for at school?",
     {"You let the biology lab's locusts out and were caught with one in your blazer pocket.",
      "You forged a sick note from your mum and spelt her name wrong.",
      "You sold homework answers, until a teacher bought a set."}},
    {"First job", "What was the worst moment in your first job?",
     {"You shut yourself in the walk-in fridge at a butcher's and were found by a customer.",
      "You sent a reply-to-all complaining about the boss, to the boss.",
      "You delivered papers to the wrong street for a fortnight before anyone complained."}},
    {"Fancy dress", "What is the worst costume you have ever worn?",
     {"You went as a Christmas tree with real lights and had to stand by a socket all night.",
      "You turned up as a pirate to what turned out to be a black tie do.",
      "You hired a gorilla suit and the zip jammed until the morning."}},
    {"Animal encounter", "Tell us about a run-in with an animal.",
     {"A seagull took a whole pasty out of your hand and you chased it down the prom.",
      "A cow leant on your car in a country lane and snapped the wing mirror off.",
      "A goose followed you home and sat on your doorstep for two days."}},
    {"DIY disaster", "What is your worst attempt at fixing something yourself?",
     {"You drilled through a water pipe hanging a picture and held your thumb on it for an hour.",
      "You built a wardrobe back to front and lived with it facing the wall.",
      "You painted a door shut and had to climb out of the window."}},
    {"Brush with the law", "When did you last have to explain yourself to someone in uniform?",
     {"A policeman stopped you carrying a shop dummy home at 2 am, and gave you both a lift.",
      "You were held at customs over a suitcase full of cheese.",
      "A traffic warden found you asleep in the car on double yellows and let you off."}},
    {"Stage fright", "Tell us about a time you performed in front of people.",
     {"You played a tree in the school play and fainted into the manger.",
      "You sang karaoke at a wedding and the DJ faded you out halfway through.",
      "You read the wrong reading at a carol service and carried on to the end."}},
    {"Bad haircut", "What is the worst thing ever done to your hair?",
     {"A trainee dyed it green by mistake the day before a wedding.",
      "You cut your own fringe with the kitchen scissors and wore a hat for a month.",
      "A barber abroad misunderstood you and shaved the lot off."}},
    {"Mistaken identity", "When were you taken for someone else?",
     {"A stranger hugged you at a station thinking you were her nephew, and you went along with it.",
      "You were handed the keys to a hire van meant for someone else with your name.",
      "A waiter insisted you were a regular and brought you 'the usual'."}},
    {"Christmas past", "What went wrong one Christmas?",
     {"The turkey was still frozen at noon, so lunch was fish fingers with all the trimmings.",
      "The dog ate a whole tin of chocolates and you spent Boxing Day at the vet.",
      "A power cut hit at two o'clock and you finished the roast on a camping stove."}},
    {"Small win", "What is the best thing you have ever won?",
     {"A year's supply of cat food in a raffle, and you don't have a cat.",
      "A meat hamper at a pub quiz you had joined by accident.",
      "A fiver on a scratch card, which you framed instead of cashing."}},
    {"Wrong number", "What message did you send to the wrong person?",
     {"You texted 'on my way, put the kettle on' to your dentist.",
      "You sent a moan about your mother-in-law to your mother-in-law.",
      "You sent a photo of a rash, meant for the doctor, to the school parents' group."}},
    {"Night out", "How did a night out end somewhere you didn't expect?",
     {"You fell asleep on the last train and woke up in the depot.",
      "You ended up judging a village dog show at nine the next morning.",
      "You wandered into a stranger's birthday party and gave a speech."}},
    {"Sporting glory", "What is your proudest or most painful sporting moment?",
     {"You scored the winning goal for the other side in a works five-a-side.",
      "You came last in the parents' race and pulled a hamstring doing it.",
      "You beat a hotel's table tennis champion on holiday and retired undefeated."}},
    {"Secret skill", "What can you do that nobody here knows about?",
     {"You can recite the shipping forecast areas in order, after a summer on a fishing boat.",
      "You can juggle, taught by a cousin who ran off to circus school.",
      "You hold a certificate in sheep shearing from a school trip."}},
    {"The neighbours", "Tell us about a neighbour you won't forget.",
     {"One kept a parrot that learned your doorbell, and you answered the door to nobody for weeks.",
      "One mowed your lawn every week uninvited and then sent a bill.",
      "One left a marrow on your step every autumn and never said a word about it."}},
    {"Childhood belief", "What did you believe as a child that turned out to be wrong?",
     {"You thought the ice cream van played its music when it had run out.",
      "You believed your grandad had invented the roundabout.",
      "You thought newsreaders could see you, and got dressed to watch."}},
}};

}  // namespace yule

# Looking after your Knob’s battery

Your Knob has a small rechargeable lithium polymer (LiPo) battery inside: 3.7 V, 600 or 800 mAh, a fraction of the size of a phone’s. Look after it as you would any rechargeable gadget.

## Charging

- Use a USB-C cable and an ordinary USB charger or port.
- Charge it on a hard, flat surface such as a table. Not on a bed or a sofa, and not under anything.
- Charge it while someone is in and awake. Unplug it when you go out or go to bed.
- Charging is a job for a grown-up.

## Day to day

- Keep it away from heat: radiators, sunny windowsills, a parked car.
- Keep it dry. Don’t open the case, and don’t crush, bend or pierce it.
- After a hard knock or a soaking, stop using it until it has been checked.

## Stop using it if

- the case bulges or the screen lifts
- it gets hot, not just warm
- it smells odd, hisses or leaks.

Unplug it and don’t charge it again. Leave it on something that can’t burn, away from anything that can, and tell whoever gave it to you.

**Smoke or flames? Get everyone out, stay out and call 999.**

## When it’s finished with

Never put it in a bin: batteries start fires in bin lorries. Take it to a recycling centre, or to a shop that collects batteries and small electricals.

## About this Knob

It was built by hand as a present, from a Waveshare development board. It hasn’t been through the safety tests a shop-bought product has.

github.com/gazoodle/pass-the-knob

<!-- The card ends here. tools/battery-card prints everything above this line. -->

## Printing the card

Everything above is also a card, 65 mm square, to go in the box with a Knob:

- [One card](battery-card.pdf), on a page the size of the card.
- [Twelve cards on a sheet of A4](battery-cards-a4.pdf), with marks to cut along.

Print at 100%, or “actual size”, and not “fit to page”: the type is small, and scaling the
page makes it smaller. A laser printer, or an inkjet at its best quality, keeps it readable.

`python3 tools/battery-card` makes both again from this page, so change the words here and
nowhere else.

## If you’re building a Knob yourself

The board is sold with a battery and without one. If you fit your own:

- Buy a cell that has its protection circuit fitted (the small board under the tape where the
  wires join), from a seller who can tell you who made it and give you its data sheet.
- Check which way round the plug is wired before you connect it. Cells are sold wired both
  ways, and the wrong way can destroy the board or the cell.
- Make sure it sits in the case without being squeezed, and that no screw or edge can reach it.
- Check the data sheet’s charging current against the board’s. This hasn’t been measured
  on a Knob yet ([battery bench](battery-bench.md)).

Whoever fits the battery is answerable for it. If you give the Knob to somebody, give them
this page too.

## Where the advice comes from

It is the advice fire services give for anything with a lithium battery, cut down to fit a card:

- [London Fire Brigade: batteries and chargers](https://www.london-fire.gov.uk/safety/the-home/electrical-items/batteries-and-chargers/)
- [Scottish Fire and Rescue Service: lithium-ion batteries](https://www.firescotland.gov.uk/at-home/lithium-ion-batteries)
- [GOV.UK: recycling batteries and electrical waste](https://www.gov.uk/guidance/consumer-products-recycling-batteries-and-electrical-waste)
- [Recycle Your Electricals](https://www.recycleyourelectricals.org.uk/), to find somewhere that takes them

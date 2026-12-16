// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The browsers of tools/playtest: a phone for each player who has one, the big screen if the
// table has one, and the knob's own screen, photographed from tools/sim.mjs's /dial page. A
// player is shown their phone as a picture and as a numbered list of what can be pressed or
// typed in, and acts by number, as a finger would.
import { createHash } from 'node:crypto';
import { existsSync, readdirSync } from 'node:fs';
import { homedir } from 'node:os';
import { join } from 'node:path';
import { chromium } from 'playwright-core';

// The headless Chromium that Playwright keeps, as tools/look finds it. CHROME names another.
function browserPath() {
  if (process.env.CHROME) return process.env.CHROME;
  const cache = join(homedir(), 'Library/Caches/ms-playwright');
  const found = (existsSync(cache) ? readdirSync(cache) : [])
    .filter(name => name.startsWith('chromium_headless_shell-'))
    .sort()
    .reverse()
    .flatMap(name => readdirSync(join(cache, name)).map(inner => join(cache, name, inner, 'chrome-headless-shell')))
    .find(existsSync);
  if (!found) throw new Error('No browser: set CHROME, or install Playwright\'s Chromium (npx playwright install chromium-headless-shell)');
  return found;
}

const phoneSize = { viewport: { width: 390, height: 844 }, isMobile: true, hasTouch: true, deviceScaleFactor: 1 };

// Marks what can be pressed or typed in on the page with data-pt numbers, and describes each.
// Runs in the page.
function markControls() {
  // checkVisibility, because what is inside a closed <details> still has a box, and was listed
  // as something to press: nobody could open the marshal's controls, and taps on what was in
  // them timed out (the runs of 2026-12-14).
  const shown = element => element.checkVisibility();
  const label = element =>
    (element.labels?.[0]?.innerText || element.getAttribute('aria-label') || element.innerText || element.value || element.placeholder || element.title || '')
      .replace(/\s+/g, ' ')
      .trim()
      .slice(0, 80);
  // A control marked last time and hidden since keeps its old number unless it is cleared.
  document.querySelectorAll('[data-pt]').forEach(element => delete element.dataset.pt);
  const controls = [...document.querySelectorAll('button, a[href], input, select, textarea, summary, [role=button], [onclick]')].filter(
    element => shown(element) && !element.disabled && element.type !== 'hidden',
  );
  return controls.map((element, index) => {
    element.dataset.pt = index + 1;
    const below = element.getBoundingClientRect().top > innerHeight ? ' (further down)' : element.getBoundingClientRect().bottom < 0 ? ' (further up)' : '';
    const tag = element.tagName.toLowerCase();
    let what;
    if (tag === 'select') what = `a list to choose from, "${label(element)}", showing "${element.selectedOptions[0]?.text ?? ''}", with ${[...element.options].map(option => `"${option.text}"`).join(', ')}`;
    else if (tag === 'textarea' || (tag === 'input' && !['checkbox', 'radio', 'button', 'submit', 'range'].includes(element.type)))
      what = `a box to type in${element.placeholder ? ` saying "${element.placeholder}"` : ''}${element.labels?.[0] ? ` labelled "${element.labels[0].innerText.trim()}"` : ''}, holding "${element.value}"`;
    else if (element.type === 'checkbox' || element.type === 'radio') what = `a ${element.type === 'radio' ? 'choice' : 'tick box'} "${label(element)}", ${element.checked ? 'on' : 'off'}`;
    else if (tag === 'a') what = `a link "${label(element)}"`;
    else if (tag === 'summary') what = `a heading that ${element.parentElement.open ? 'closes' : 'opens'} when pressed, "${label(element)}"`;
    else what = `a button "${label(element)}"`;
    return `[${index + 1}] ${what}${below}`;
  });
}

export async function openBrowsers({ base, people, bigScreen, fault }) {
  const browser = await chromium.launch({ executablePath: browserPath() });

  // The knob's own Wi-Fi reaches nothing but the knob, so neither does a phone here: a link off
  // the knob's pages fails, as it would at the table, and this computer fetches nothing outside.
  const origin = new URL(base).origin;
  const context = async options => {
    const made = await browser.newContext(options);
    await made.route(url => url.origin !== origin, route => route.abort('internetdisconnected'));
    return made;
  };

  // Anything a page gets wrong is kept for the report: an error, or a dialog the pages mustn't use.
  const watch = (page, whose) => {
    page.on('pageerror', error => fault(`${whose}'s page threw: ${error.message}`));
    page.on('console', message => message.type() === 'error' && fault(`${whose}'s page logged an error: ${message.text().slice(0, 200)} (${message.location().url})`));
    page.on('dialog', dialog => {
      fault(`${whose}'s page showed a browser dialog, which the pages must not use: ${dialog.message()}`);
      dialog.dismiss();
    });
  };

  const phones = new Map();
  for (const person of people.filter(person => person.phone)) {
    const page = await (await context(phoneSize)).newPage();
    watch(page, person.name);
    await page.clock.install();
    await page.clock.pauseAt(Date.now());
    phones.set(person.name, { page, open: false, seen: '' });
  }

  let big = null;
  if (bigScreen) {
    big = await (await context({ viewport: { width: 960, height: 540 } })).newPage();
    watch(big, 'The big screen');
    await big.clock.install();
    await big.clock.pauseAt(Date.now());
    await big.goto(`${base}/?big-screen`);
  }

  const dial = await (await context({ viewport: { width: 420, height: 420 } })).newPage();
  await dial.goto(`${base}/dial`);

  return {
    // The evening moves on faster than this computer's clock, and the pages' clocks go with
    // it, as the engine's does. Without this a page's countdown of 8 seconds outlasted a
    // minute of the evening, and Yule's table was never ready (the run of 2026-12-14 23:24).
    // The clocks are stopped but for this, or they count this computer's seconds as well, and
    // a phone's three minutes were up 40 seconds before the knob's (the run of 2026-12-15).
    async advance(ms) {
      await Promise.all([...[...phones.values()].map(phone => phone.page), ...(big ? [big] : [])].map(page => page.clock.runFor(ms)));
    },

    // Waits for the pages to have heard the knob and said who they are again. When a game
    // starts, every page loads the game's own, and for that moment the knob has no marshal
    // and nobody ready: a picture taken then showed "Tap to start" on a knob that a moment
    // later said to ask the marshal (the run of 2026-12-15).
    async settle() {
      const pages = [...[...phones.values()].filter(phone => phone.open).map(phone => phone.page), ...(big ? [big] : [])];
      await new Promise(resolve => setTimeout(resolve, 150));
      await Promise.all(pages.map(page => page.waitForLoadState('load', { timeout: 5000 }).catch(() => {})));
      await new Promise(resolve => setTimeout(resolve, 150));
    },

    // The knob's screen as it is now, as a PNG.
    async knob() {
      await dial.evaluate(
        () =>
          new Promise(resolve => {
            glass.onload = glass.onerror = resolve;
            glass.src = `/dial.bmp?${Date.now()}`;
          }),
      );
      return dial.locator('#glass').screenshot();
    },

    // What the big screen shows, and whether it has changed since `seen`, a mark of the last look.
    async bigScreen(seen) {
      if (!big) return null;
      const picture = await big.screenshot({ type: 'jpeg', quality: 60 });
      const mark = createHash('sha1').update(picture).digest('hex');
      return { picture, mark, changed: mark !== seen };
    },

    // What a camera makes of each code the big screen shows, from the left: the console's page
    // draws the knob's joining codes (web/index.html), the Wi-Fi's first if there are two.
    async bigScreenCodes() {
      const count = big ? await big.locator('#codes svg').count().catch(() => 0) : 0;
      return count === 2 ? ['wifi', 'page'] : count === 1 ? ['page'] : [];
    },

    // What a player sees on their phone: a picture, the words and the controls.
    async phone(name, reads) {
      const phone = phones.get(name);
      if (!phone.open) return { open: false };
      const page = phone.page;
      await page.waitForLoadState('domcontentloaded').catch(() => {});
      const controls = await page.evaluate(markControls).catch(() => []);
      phone.controls = controls;
      const words = (await page.innerText('body').catch(() => '')).replace(/\s+/g, ' ').trim().split(' ');
      const text = words.length > reads ? `${words.slice(0, reads).join(' ')} … (you didn't read the rest)` : words.join(' ');
      const picture = await page.screenshot({ type: 'jpeg', quality: 60 });
      return { open: true, picture, text, controls };
    },

    // The phone's camera on a code: the knob's page, or its settings, open in the browser.
    async open(name, path) {
      const phone = phones.get(name);
      phone.open = true;
      await phone.page.goto(`${base}${path}`).catch(error => fault(`${name}'s phone couldn't open ${path}: ${error.message}`));
    },

    // A finger on the phone. Says what happened, for the player's memory.
    async act(name, action) {
      const phone = phones.get(name);
      if (!phone?.open) return "Your phone isn't showing the knob's page.";
      const page = phone.page;
      // A page redraws as the knob tells it things, so the control the player saw is found again
      // by what it is, as a finger finds "I'm ready" wherever it has moved to.
      let item = action.item;
      if (item !== undefined) {
        const what = control => control?.replace(/^\[\d+\] /, '').replace(/ \((further down|further up)\)$/, '');
        const before = (phone.controls ?? []).map(what);
        const seen = before[item - 1];
        const now = (await page.evaluate(markControls).catch(() => [])).map(what);
        // Several may read the same, as each row's "Rename" does: the one meant is as far down
        // those as it was. The first of them renamed the wrong person (the run of 2026-12-15).
        const nth = before.slice(0, item - 1).filter(other => other === seen).length;
        const same = now.flatMap((other, index) => (other === seen ? [index + 1] : []));
        item = same[nth] ?? same[0] ?? 0;
        if (!item) return `What you meant to use${seen ? `, ${seen},` : ''} isn't on your phone now: the page has changed.`;
      }
      const control = page.locator(`[data-pt="${item}"]`);
      try {
        if (action.tool === 'press_phone') await control.tap({ timeout: 3000 });
        else if (action.tool === 'type_on_phone') {
          // A phone shows only the number keys for such a box, so words can't be typed in it.
          if ((await control.getAttribute('type')) === 'number' && !/^\d+$/.test(action.text.trim())) return 'That box only takes a number: the keyboard had no letters.';
          await control.fill(action.text, { timeout: 3000 });
        }
        else if (action.tool === 'choose_on_phone') await control.selectOption({ label: action.option }, { timeout: 3000 });
        else if (action.tool === 'scroll_phone') await page.mouse.wheel(0, action.direction === 'down' ? 600 : -600);
        else if (action.tool === 'reload_phone') await page.reload();
        else if (action.tool === 'back_phone') await page.goBack();
        await page.waitForTimeout(300); // The page's own answer, and the knob's, to arrive.
        return 'Done.';
      } catch (error) {
        fault(`${name}'s ${action.tool} on [${action.item}] failed in the playtest's browser: ${error.message.split('\n')[0]}${error.message.match(/\n.*intercepts pointer events/)?.[0].trim().replace(/^/, ', because ') ?? ''}`);
        return 'Nothing happened.';
      }
    },

    close: () => browser.close(),
  };
}

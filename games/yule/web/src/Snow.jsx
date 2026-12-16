// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

import { useEffect, useRef } from 'react';

// Snow falling behind the page. It is drawn on one canvas, stops while the page is hidden, and
// isn't drawn at all for someone who has asked their phone for less motion.
export default function Snow() {
  const canvas = useRef(null);
  useEffect(() => {
    if (matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    const surface = canvas.current;
    const pen = surface.getContext('2d');
    let width, height, frame;
    const resize = () => {
      const scale = Math.min(devicePixelRatio || 1, 2);
      width = surface.clientWidth;
      height = surface.clientHeight;
      surface.width = width * scale;
      surface.height = height * scale;
      pen.setTransform(scale, 0, 0, scale, 0, 0);
    };
    resize();
    addEventListener('resize', resize);

    const flakes = Array.from({ length: 70 }, () => ({
      x: Math.random(),
      y: Math.random(),
      size: 1 + Math.random() * 2.6,
      fall: 0.018 + Math.random() * 0.045, // Screen heights a second: big flakes are nearer and faster.
      sway: Math.random() * Math.PI * 2,
    }));
    let last = performance.now();
    const draw = now => {
      const elapsed = Math.min((now - last) / 1000, 0.1);
      last = now;
      pen.clearRect(0, 0, width, height);
      pen.fillStyle = '#fff'; // Set every frame: resizing the canvas resets it to black.
      for (const flake of flakes) {
        flake.y += flake.fall * flake.size * 0.5 * elapsed;
        flake.sway += elapsed;
        if (flake.y > 1.02) {
          flake.y = -0.02;
          flake.x = Math.random();
        }
        pen.globalAlpha = 0.25 + flake.size / 5;
        pen.beginPath();
        pen.arc(flake.x * width + Math.sin(flake.sway) * 12, flake.y * height, flake.size, 0, Math.PI * 2);
        pen.fill();
      }
      frame = requestAnimationFrame(draw);
    };
    frame = requestAnimationFrame(draw);
    return () => {
      cancelAnimationFrame(frame);
      removeEventListener('resize', resize);
    };
  }, []);
  return <canvas ref={canvas} className="snow" aria-hidden="true" />;
}

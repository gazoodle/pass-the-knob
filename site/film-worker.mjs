// Cloudflare static assets return the full MP4 even when the player seeks.
export default {
  async fetch(request, { ASSETS }) {
    const response = await ASSETS.fetch(request);
    if (response.status !== 200 || request.method !== 'GET' ||
        response.headers.get('Content-Type') !== 'video/mp4') return response;
    const headers = new Headers(response.headers);
    headers.set('Accept-Ranges', 'bytes');
    headers.set('Cache-Control', 'no-cache');
    const validator = request.headers.get('If-Range');
    const range = /^bytes=(\d*)-(\d*)$/.exec(request.headers.get('Range'));
    if (!range || (!range[1] && !range[2]) ||
        (validator && (!validator.startsWith('"') || validator !== headers.get('ETag'))))
      return new Response(response.body, { headers });
    const film = await response.arrayBuffer();
    const size = film.byteLength;
    const from = range[1] ? Number(range[1]) : Math.max(0, size - Number(range[2]));
    const to = range[1] && range[2] ? Math.min(Number(range[2]), size - 1) : size - 1;
    if (from > to) return new Response(null, { status: 416, headers: { 'Content-Range': 'bytes */' + size } });
    headers.set('Content-Range', `bytes ${from}-${to}/${size}`);
    return new Response(film.slice(from, to + 1), { status: 206, headers });
  }
};

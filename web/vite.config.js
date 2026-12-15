// The console's pages: its own, shown while no game is running, and the kit's specimen.
import { page } from '../vite.page.js';

export default page({ build: { rollupOptions: { input: ['index.html', 'specimen.html'] } } });

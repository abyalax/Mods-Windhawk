/**
 * Dynamic Island Sound Engine (Web Audio API)
 * Zero external audio files required. Synthesizes UI interaction sounds on the fly.
 */
class IslandSoundEngine {
    constructor() {
        this.ctx = null;
        this.enabled = true;
        this.volume = 0.25; // Master gain (0.0 to 1.0)
    }

    // Lazily initialize or resume AudioContext (browsers require a user gesture first)
    init() {
        if (!this.ctx) {
            const AudioContext = window.AudioContext || window.webkitAudioContext;
            this.ctx = new AudioContext();
        }
        if (this.ctx.state === "suspended") {
            this.ctx.resume();
        }
    }

    /**
     * Play a synthesized UI sound effect
     * @param {'hover' | 'click' | 'blink' | 'happy' | 'curious'} type
     */
    play(type) {
        if (!this.enabled) return;
        this.init();

        const now = this.ctx.currentTime;
        const osc = this.ctx.createOscillator();
        const gain = this.ctx.createGain();

        osc.connect(gain);
        gain.connect(this.ctx.destination);

        switch (type) {
            case "hover":
                // Soft rising pop when cursor enters the island
                osc.type = "sine";
                osc.frequency.setValueAtTime(420, now);
                osc.frequency.exponentialRampToValueAtTime(680, now + 0.08);
                gain.gain.setValueAtTime(this.volume * 0.6, now);
                gain.gain.exponentialRampToValueAtTime(0.001, now + 0.09);
                osc.start(now);
                osc.stop(now + 0.09);
                break;

            case "click":
                // Tactile dual-tone chirp on click/tap
                osc.type = "triangle";
                osc.frequency.setValueAtTime(580, now);
                osc.frequency.exponentialRampToValueAtTime(920, now + 0.06);
                osc.frequency.exponentialRampToValueAtTime(740, now + 0.14);
                gain.gain.setValueAtTime(this.volume, now);
                gain.gain.exponentialRampToValueAtTime(0.001, now + 0.15);
                osc.start(now);
                osc.stop(now + 0.15);
                break;

            case "blink":
                // Subtle low tick for eye blink
                osc.type = "sine";
                osc.frequency.setValueAtTime(240, now);
                osc.frequency.exponentialRampToValueAtTime(140, now + 0.04);
                gain.gain.setValueAtTime(this.volume * 0.25, now);
                gain.gain.exponentialRampToValueAtTime(0.001, now + 0.045);
                osc.start(now);
                osc.stop(now + 0.045);
                break;

            case "happy":
                // Playful ascending arpeggio
                osc.type = "sine";
                osc.frequency.setValueAtTime(523.25, now); // C5
                osc.frequency.setValueAtTime(659.25, now + 0.06); // E5
                osc.frequency.setValueAtTime(783.99, now + 0.12); // G5
                gain.gain.setValueAtTime(this.volume * 0.8, now);
                gain.gain.exponentialRampToValueAtTime(0.001, now + 0.22);
                osc.start(now);
                osc.stop(now + 0.22);
                break;

            case "curious":
                // Pitch bend upward like a question
                osc.type = "sine";
                osc.frequency.setValueAtTime(360, now);
                osc.frequency.exponentialRampToValueAtTime(620, now + 0.16);
                gain.gain.setValueAtTime(this.volume * 0.7, now);
                gain.gain.exponentialRampToValueAtTime(0.001, now + 0.18);
                osc.start(now);
                osc.stop(now + 0.18);
                break;

            default:
                break;
        }
    }
}

// --- Usage Example ---
const sound = new IslandSoundEngine();

// Trigger sounds on element events
const islandEl = document.querySelector(".dynamic-island");

islandEl?.addEventListener("mouseenter", () => sound.play("hover"));
islandEl?.addEventListener("click", () => sound.play("click"));
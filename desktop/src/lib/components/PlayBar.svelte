<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";

  const nickname = $derived(launcher.settings.nickname);
  const invalidNick = $derived(nickname.length > 0 && !launcher.nicknameReady);
  const label = $derived(launcher.launched ? "See you in San Andreas" : launcher.launching ? "Starting" : "Play");
</script>

<div class="bar">
  <label class="nick" class:invalid={invalidNick}>
    <span class="eyebrow">Nickname</span>
    <span class="control">
      <Icon name="user" size={16} />
      <input
        value={nickname}
        maxlength="24"
        spellcheck="false"
        autocomplete="off"
        placeholder="CJ"
        oninput={(event) => launcher.setNickname(event.currentTarget.value)}
        onkeydown={(event) => event.key === "Enter" && launcher.play()}
      />
    </span>
  </label>

  <div class="go">
    <button
      class="play"
      class:busy={launcher.launching}
      class:done={launcher.launched}
      disabled={launcher.blocker !== null || launcher.launching}
      onclick={() => launcher.play()}
    >
      <span class="shine" aria-hidden="true"></span>
      {#if !launcher.launching}
        <Icon name="play" size={20} filled />
      {/if}
      <span class="text">{label}</span>
    </button>
    <p
      class="why"
      class:bad={launcher.notice?.tone === "bad"}
      class:good={launcher.notice?.tone === "good"}
      class:warn={!launcher.notice && !launcher.blocker && launcher.caution !== null}
    >
      {launcher.notice?.text ?? launcher.blocker ?? launcher.caution ?? "Downloads the world, then drops you in."}
    </p>
  </div>
</div>

<style>
  .bar {
    display: flex;
    align-items: flex-start;
    justify-content: space-between;
    gap: 24px;
    padding: 18px;
    border-radius: var(--radius-l);
    background: rgba(13, 11, 19, 0.72);
    border: 1px solid var(--line);
    backdrop-filter: blur(18px);
  }

  :global(.calm) .bar {
    backdrop-filter: none;
    background: rgba(13, 11, 19, 0.96);
  }

  .nick {
    display: grid;
    gap: 8px;
    width: 280px;
  }

  .control {
    display: flex;
    align-items: center;
    gap: 10px;
    height: 52px;
    padding: 0 14px;
    border-radius: var(--radius);
    color: var(--faint);
    background: rgba(0, 0, 0, 0.35);
    border: 1px solid var(--line);
    transition:
      border-color 160ms var(--ease),
      box-shadow 160ms var(--ease);
  }

  .control:focus-within {
    border-color: rgba(255, 106, 61, 0.6);
    box-shadow: 0 0 0 3px rgba(255, 106, 61, 0.14);
    color: var(--orange);
  }

  .invalid .control {
    border-color: rgba(255, 93, 108, 0.55);
  }

  input {
    flex: 1;
    min-width: 0;
    height: 100%;
    border: 0;
    outline: none;
    background: none;
    font-size: 17px;
    font-weight: 620;
    color: var(--text);
    user-select: text;
  }

  input::placeholder {
    color: var(--faint);
  }

  .go {
    display: grid;
    justify-items: end;
    gap: 8px;
  }

  .play {
    position: relative;
    overflow: hidden;
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 12px;
    min-width: 300px;
    height: 76px;
    padding: 0 36px;
    border-radius: var(--radius);
    background: var(--sunset);
    color: #1d0a10;
    box-shadow:
      0 12px 40px -10px rgba(255, 106, 61, 0.65),
      0 0 0 1px rgba(255, 255, 255, 0.12) inset;
    transition:
      transform 180ms var(--ease),
      box-shadow 180ms var(--ease),
      filter 180ms var(--ease);
  }

  .play:hover:not(:disabled) {
    transform: translateY(-2px);
    box-shadow:
      0 18px 50px -12px rgba(232, 51, 111, 0.75),
      0 0 0 1px rgba(255, 255, 255, 0.18) inset;
  }

  .play:active:not(:disabled) {
    transform: translateY(0);
  }

  .play:disabled:not(.busy) {
    background: var(--surface-strong);
    color: var(--faint);
    box-shadow: 0 0 0 1px var(--line) inset;
  }

  .text {
    font-family: var(--font-display);
    font-size: 34px;
    letter-spacing: 0.08em;
    text-transform: uppercase;
    line-height: 1;
    padding-top: 2px;
  }

  .done .text {
    font-size: 22px;
  }

  .shine {
    position: absolute;
    inset: 0;
    background: linear-gradient(110deg, transparent 35%, rgba(255, 255, 255, 0.45) 50%, transparent 65%);
    transform: translateX(-110%);
  }

  .play:hover:not(:disabled) .shine {
    transition: transform 700ms var(--ease);
    transform: translateX(110%);
  }

  .busy {
    cursor: progress;
  }

  .busy .shine {
    background: repeating-linear-gradient(
      -45deg,
      rgba(255, 255, 255, 0.18) 0 14px,
      transparent 14px 28px
    );
    transform: none;
    animation: stripes 700ms linear infinite;
    inset: 0 -40px 0 0;
  }

  @keyframes stripes {
    to {
      transform: translateX(-39.6px);
    }
  }

  .why {
    margin: 0;
    max-width: 340px;
    min-height: 18px;
    font-size: 12.5px;
    text-align: right;
    color: var(--muted);
  }

  .why.bad {
    color: var(--bad);
  }

  .why.good {
    color: var(--good);
  }

  .why.warn {
    color: var(--warn);
  }
</style>

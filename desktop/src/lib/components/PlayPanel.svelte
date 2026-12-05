<script lang="ts">
  import { launcher } from "../launcher.svelte";

  const nickname = $derived(launcher.settings.nickname);
  const invalidNick = $derived(nickname.length > 0 && !launcher.nicknameReady);
  const label = $derived(launcher.launched ? "See you in San Andreas" : launcher.launching ? "Starting" : "Play");
  const tone = $derived(
    launcher.notice?.tone ?? (launcher.blocker ? "bad" : launcher.caution ? "warn" : null),
  );
  const message = $derived(
    launcher.notice?.text ?? launcher.blocker ?? launcher.caution ?? "Downloads the world, then drops you in.",
  );
</script>

<section class="play panel accent">
  <label class="field">
    <span class="label">Nickname</span>
    <input
      class="input"
      class:invalid={invalidNick}
      value={nickname}
      maxlength="24"
      spellcheck="false"
      autocomplete="off"
      placeholder="CJ"
      oninput={(event) => launcher.setNickname(event.currentTarget.value)}
      onkeydown={(event) => event.key === "Enter" && launcher.play()}
    />
  </label>

  <button
    class="go gothic"
    class:busy={launcher.launching}
    class:long={launcher.launched}
    disabled={launcher.blocker !== null || launcher.launching}
    onclick={() => launcher.play()}
  >
    {label}
  </button>

  <p class="why">
    {#if tone}<span class="dot {tone}"></span>{/if}
    <span>{message}</span>
  </p>
</section>

<style>
  .play {
    display: flex;
    flex-direction: column;
    gap: 8px;
    padding: 12px 14px;
  }

  .play .input {
    height: 36px;
  }

  .go {
    height: 54px;
    flex: none;
    background: var(--ink);
    color: var(--paper);
    border: 2px solid var(--ink);
    font-size: 42px;
    line-height: 1;
    padding-bottom: 4px;
    transition:
      background 140ms var(--ease),
      color 140ms var(--ease);
  }

  .go:hover:not(:disabled) {
    background: var(--paper);
    color: var(--ink);
  }

  .go:disabled {
    background: transparent;
    color: var(--fg);
    border: 2px dashed currentColor;
    opacity: 0.55;
  }

  .go.busy {
    animation: fade 1s ease-in-out infinite;
  }

  .go.long {
    font-size: 26px;
  }

  .why {
    display: flex;
    align-items: baseline;
    gap: 7px;
    min-height: 17px;
    max-height: 34px;
    overflow: hidden;
    font-size: 12.5px;
    line-height: 1.3;
  }

  .why .dot {
    transform: translateY(-1px);
  }
</style>

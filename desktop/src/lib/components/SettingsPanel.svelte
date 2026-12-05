<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { shortPath } from "../format";
  import Icon from "./Icon.svelte";

  const DISCORD_URL = "https://discord.gg/Z3ugSgFJMU";
  const REPO_URL = "https://github.com/notfrancois/CoopAndreas";

  let keyDraft = $state(launcher.key?.key ?? "");
  let copied = $state(false);
  let checking = $state(false);

  const exeText = $derived.by(() => {
    switch (launcher.game?.exe) {
      case "ok":
        return "gta_sa.exe is version 1.0 US";
      case "steam":
        return "Steam or Rockstar Launcher build: downgrade it to 1.0 US";
      case "unknown":
        return "gta_sa.exe is not a recognized 1.0 US build; it may not work";
      default:
        return "gta_sa.exe not found in this folder";
    }
  });

  async function copyCommand() {
    if (!launcher.key) {
      return;
    }
    await launcher.copy(launcher.key.command);
    copied = true;
    setTimeout(() => (copied = false), 1600);
  }

  async function saveKey() {
    checking = true;
    await launcher.setBetaKey(keyDraft);
    checking = false;
  }

  async function redetect() {
    checking = true;
    await launcher.redetectGame();
    checking = false;
  }
</script>

<svelte:window onkeydown={(event) => event.key === "Escape" && (launcher.settingsOpen = false)} />

<div class="scrim" role="presentation" onclick={() => (launcher.settingsOpen = false)}></div>
<aside class="panel" aria-label="Settings">
  <header>
    <h2>Settings</h2>
    <button class="btn ghost icon" aria-label="Close settings" onclick={() => (launcher.settingsOpen = false)}>
      <Icon name="close" />
    </button>
  </header>

  <div class="scroll">
    <section>
      <div class="section-head">
        <span class="num mono">01</span>
        <div>
          <h3>Game folder</h3>
          <p>Your GTA San Andreas 1.0 US install with CoopAndreas copied into it.</p>
        </div>
      </div>
      <div class="path mono" title={launcher.game?.dir}>{launcher.game?.dir ? shortPath(launcher.game.dir) : "No folder selected"}</div>
      <ul class="checks">
        <li class:ok={launcher.game?.exe === "ok"}>
          <Icon name={launcher.game?.exe === "ok" ? "check" : "alert"} size={14} />
          {exeText}
        </li>
        <li class:ok={launcher.game?.modInstalled}>
          <Icon name={launcher.game?.modInstalled ? "check" : "alert"} size={14} />
          {launcher.game?.modInstalled
            ? "CoopAndreas files installed"
            : `Missing: ${launcher.game?.missingFiles.join(", ") || "CoopAndreas files"}`}
        </li>
      </ul>
      <div class="row">
        <button class="btn" onclick={() => launcher.pickGameDir()}><Icon name="folder" size={15} />Browse</button>
        <button class="btn ghost" disabled={checking} onclick={redetect}><Icon name="refresh" size={15} />Check again</button>
      </div>
    </section>

    <section>
      <div class="section-head">
        <span class="num mono">02</span>
        <div>
          <h3>Beta key</h3>
          <p>Alpha builds need a free key. Send this command to the bot in the CoopAndreas Discord.</p>
        </div>
      </div>
      <div class="command">
        <span class="mono">{launcher.key?.command ?? "/gen"}</span>
        <button class="btn ghost small" onclick={copyCommand}>
          <Icon name={copied ? "check" : "copy"} size={14} />{copied ? "Copied" : "Copy"}
        </button>
      </div>
      <button class="btn ghost link" onclick={() => launcher.open(DISCORD_URL)}>
        Open Discord <Icon name="external" size={13} />
      </button>
      <label class="field">
        <span>Key from the bot</span>
        <span class="key-row">
          <input
            class="input mono"
            class:invalid={!!keyDraft && launcher.key?.key === keyDraft.trim() && !launcher.keyReady}
            bind:value={keyDraft}
            maxlength="10"
            spellcheck="false"
            placeholder="10 characters"
            onkeydown={(event) => event.key === "Enter" && saveKey()}
          />
          <button class="btn" disabled={checking || keyDraft.trim() === launcher.key?.key} onclick={saveKey}>Verify</button>
        </span>
        {#if launcher.keyReady}
          <span class="hint ok"><Icon name="check" size={13} /> Key matches this PC</span>
        {:else if launcher.key?.key}
          <span class="hint bad">This key belongs to another PC or has a typo.</span>
        {/if}
      </label>
    </section>

    <section>
      <div class="section-head">
        <span class="num mono">03</span>
        <div>
          <h3>Launcher</h3>
          <p>Keep the game as light as possible on older PCs.</p>
        </div>
      </div>
      <label class="toggle">
        <span>
          <strong>Close when the game starts</strong>
          <small>Frees the launcher's memory for San Andreas.</small>
        </span>
        <input
          type="checkbox"
          checked={launcher.settings.closeOnLaunch}
          onchange={(event) => launcher.setPreference("closeOnLaunch", event.currentTarget.checked)}
        />
        <i aria-hidden="true"></i>
      </label>
      <label class="toggle">
        <span>
          <strong>Reduce effects</strong>
          <small>No blur or motion. Best for integrated graphics.</small>
        </span>
        <input
          type="checkbox"
          checked={launcher.settings.reducedEffects}
          onchange={(event) => launcher.setPreference("reducedEffects", event.currentTarget.checked)}
        />
        <i aria-hidden="true"></i>
      </label>
    </section>
  </div>

  <footer>
    <span class="mono">CoopAndreas {launcher.info.version}</span>
    <button class="btn ghost small" onclick={() => launcher.open(REPO_URL)}>
      Source <Icon name="external" size={13} />
    </button>
  </footer>
</aside>

<style>
  .scrim {
    position: fixed;
    inset: 44px 0 0;
    z-index: 30;
    background: rgba(5, 4, 8, 0.45);
    animation: fade 200ms var(--ease) both;
  }

  .panel {
    position: fixed;
    top: 44px;
    right: 0;
    bottom: 0;
    z-index: 31;
    display: flex;
    flex-direction: column;
    width: 440px;
    background: linear-gradient(180deg, #15111d, #0f0c15);
    border-left: 1px solid var(--line-strong);
    box-shadow: -30px 0 80px -30px rgba(0, 0, 0, 0.9);
    animation: slide 280ms var(--ease) both;
  }

  header,
  footer {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 16px 16px 16px 24px;
  }

  header {
    border-bottom: 1px solid var(--line);
  }

  footer {
    border-top: 1px solid var(--line);
    font-size: 12px;
    color: var(--faint);
  }

  h2 {
    margin: 0;
    font-size: 17px;
    font-weight: 680;
  }

  .scroll {
    flex: 1;
    overflow-y: auto;
    padding: 8px 24px 24px;
    scrollbar-width: thin;
    scrollbar-color: var(--line-strong) transparent;
  }

  section {
    display: grid;
    gap: 12px;
    padding: 20px 0;
    border-bottom: 1px solid var(--line);
  }

  section:last-child {
    border-bottom: 0;
  }

  .section-head {
    display: flex;
    gap: 14px;
  }

  .num {
    font-size: 12px;
    color: var(--orange);
    padding-top: 2px;
  }

  h3 {
    margin: 0;
    font-size: 14.5px;
    font-weight: 650;
  }

  .section-head p {
    margin: 3px 0 0;
    font-size: 12.5px;
    color: var(--muted);
  }

  .path {
    padding: 10px 12px;
    border-radius: var(--radius-s);
    background: rgba(0, 0, 0, 0.35);
    border: 1px solid var(--line);
    font-size: 12px;
    color: var(--muted);
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }

  .checks {
    list-style: none;
    margin: 0;
    padding: 0;
    display: grid;
    gap: 6px;
    font-size: 12.5px;
  }

  .checks li {
    display: flex;
    align-items: center;
    gap: 8px;
    color: var(--warn);
  }

  .checks li.ok {
    color: var(--good);
  }

  .row {
    display: flex;
    gap: 8px;
  }

  .command {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 6px 6px 6px 14px;
    border-radius: var(--radius-s);
    background: var(--sunset-soft);
    border: 1px solid rgba(255, 138, 61, 0.22);
    font-size: 15px;
    user-select: text;
  }

  .small {
    height: 30px;
    font-size: 12.5px;
  }

  .link {
    justify-self: start;
    height: 28px;
    padding: 0 8px;
    color: var(--orange);
    font-size: 12.5px;
  }

  .key-row {
    display: flex;
    gap: 8px;
  }

  .hint.ok {
    display: inline-flex;
    align-items: center;
    gap: 6px;
    color: var(--good);
  }

  .toggle {
    position: relative;
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 16px;
    padding: 12px 14px;
    border-radius: var(--radius);
    background: var(--surface);
    border: 1px solid var(--line);
    cursor: pointer;
  }

  .toggle span {
    display: grid;
    gap: 2px;
  }

  .toggle strong {
    font-weight: 600;
    font-size: 13.5px;
  }

  .toggle small {
    color: var(--muted);
    font-size: 12px;
  }

  .toggle input {
    position: absolute;
    opacity: 0;
    pointer-events: none;
  }

  .toggle i {
    position: relative;
    flex: none;
    width: 40px;
    height: 24px;
    border-radius: 999px;
    background: var(--surface-strong);
    border: 1px solid var(--line-strong);
    transition: background 180ms var(--ease);
  }

  .toggle i::after {
    content: "";
    position: absolute;
    top: 3px;
    left: 3px;
    width: 16px;
    height: 16px;
    border-radius: 50%;
    background: var(--text);
    transition: transform 180ms var(--ease);
  }

  .toggle input:checked + i {
    background: var(--sunset);
    border-color: transparent;
  }

  .toggle input:checked + i::after {
    transform: translateX(16px);
    background: #1d0a10;
  }

  .toggle input:focus-visible + i {
    outline: 2px solid var(--orange);
    outline-offset: 2px;
  }

  @keyframes fade {
    from {
      opacity: 0;
    }
  }

  @keyframes slide {
    from {
      transform: translateX(40px);
      opacity: 0;
    }
  }
</style>

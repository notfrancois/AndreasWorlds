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
<aside class="sheet panel paper" aria-label="Settings">
  <header>
    <h2 class="gothic">Settings</h2>
    <button class="btn bare icon" aria-label="Close settings" onclick={() => (launcher.settingsOpen = false)}>
      <Icon name="close" size={18} />
    </button>
  </header>

  <div class="scroll">
    <section>
      <div class="section-head">
        <span class="num gothic">1</span>
        <div>
          <h3>Game folder</h3>
          <p>Your GTA San Andreas 1.0 US install with CoopAndreas copied into it.</p>
        </div>
      </div>
      <div class="path cond" title={launcher.game?.dir}>
        {launcher.game?.dir ? shortPath(launcher.game.dir) : "No folder selected"}
      </div>
      <ul class="checks">
        <li class:ok={launcher.game?.exe === "ok"}>
          <span class="dot" class:good={launcher.game?.exe === "ok"} class:bad={launcher.game?.exe !== "ok"}></span>
          {exeText}
        </li>
        <li class:ok={launcher.game?.modInstalled}>
          <span class="dot" class:good={launcher.game?.modInstalled} class:bad={!launcher.game?.modInstalled}></span>
          {launcher.game?.modInstalled
            ? "CoopAndreas files installed"
            : `Missing: ${launcher.game?.missingFiles.join(", ") || "CoopAndreas files"}`}
        </li>
        <li class:ok={launcher.art.length > 0}>
          <span class="dot" class:good={launcher.art.length > 0}></span>
          {launcher.art.length > 0
            ? `${launcher.art.length} loading screens found for the artwork`
            : "No loading screens found in models\\txd\\loadscs.txd"}
        </li>
      </ul>
      <div class="row">
        <button class="btn solid" onclick={() => launcher.pickGameDir()}><Icon name="folder" size={15} />Browse</button>
        <button class="btn" disabled={checking} onclick={redetect}><Icon name="refresh" size={15} />Check again</button>
      </div>
    </section>

    <section>
      <div class="section-head">
        <span class="num gothic">2</span>
        <div>
          <h3>Beta key</h3>
          <p>Alpha builds need a free key. Send this command to the bot in the CoopAndreas Discord.</p>
        </div>
      </div>
      <div class="command">
        <span class="cond">{launcher.key?.command ?? "/gen"}</span>
        <button class="btn bare" onclick={copyCommand}>
          <Icon name={copied ? "check" : "copy"} size={14} />{copied ? "Copied" : "Copy"}
        </button>
      </div>
      <button class="link" onclick={() => launcher.open(DISCORD_URL)}>
        Open the CoopAndreas Discord <Icon name="external" size={13} />
      </button>
      <label class="field">
        <span class="label">Key from the bot</span>
        <span class="key-row">
          <input
            class="input cond"
            class:invalid={!!keyDraft && launcher.key?.key === keyDraft.trim() && !launcher.keyReady}
            bind:value={keyDraft}
            maxlength="10"
            spellcheck="false"
            placeholder="10 characters"
            onkeydown={(event) => event.key === "Enter" && saveKey()}
          />
          <button class="btn solid" disabled={checking || keyDraft.trim() === launcher.key?.key} onclick={saveKey}>
            Verify
          </button>
        </span>
        {#if launcher.keyReady}
          <span class="hint ok"><span class="dot good"></span>Key matches this PC</span>
        {:else if launcher.key?.key}
          <span class="hint bad">This key belongs to another PC or has a typo.</span>
        {/if}
      </label>
    </section>

    <section>
      <div class="section-head">
        <span class="num gothic">3</span>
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
          <small>No fades, no slideshow. Best for integrated graphics.</small>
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
    <span class="cond">CoopAndreas {launcher.info.version}</span>
    <button class="link" onclick={() => launcher.open(REPO_URL)}>
      Source <Icon name="external" size={13} />
    </button>
  </footer>
</aside>

<style>
  .scrim {
    position: fixed;
    inset: 40px 0 0;
    z-index: 20;
    background: rgba(22, 19, 16, 0.55);
    animation: show 180ms var(--ease) both;
  }

  .sheet {
    position: fixed;
    top: 40px;
    right: 0;
    bottom: 0;
    z-index: 21;
    display: flex;
    flex-direction: column;
    width: 430px;
    border-left: 2px solid var(--ink);
    animation: slide 220ms var(--ease) both;
  }

  @keyframes show {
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

  header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 18px 16px 10px 24px;
  }

  h2 {
    font-size: 40px;
  }

  .scroll {
    flex: 1;
    overflow-y: auto;
    padding: 4px 24px 20px;
    scrollbar-width: thin;
  }

  section {
    display: grid;
    gap: 12px;
    padding: 18px 0;
    border-top: 2px solid var(--ink);
  }

  .section-head {
    display: grid;
    grid-template-columns: 34px 1fr;
    gap: 12px;
  }

  .num {
    display: grid;
    place-items: center;
    width: 34px;
    height: 34px;
    background: var(--ink);
    color: var(--paper);
    font-size: 24px;
  }

  h3 {
    font-size: 16px;
    font-weight: 600;
  }

  .section-head p {
    font-size: 13px;
    opacity: 0.75;
  }

  .path {
    padding: 9px 12px;
    background: var(--paper-dim);
    font-size: 14px;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .checks {
    display: grid;
    gap: 6px;
    margin: 0;
    padding: 0;
    list-style: none;
    font-size: 13.5px;
  }

  .checks li {
    display: flex;
    align-items: center;
    gap: 9px;
  }

  .checks .dot:not(.good):not(.bad) {
    opacity: 0.35;
  }

  .row,
  .key-row {
    display: flex;
    gap: 8px;
  }

  .command {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 6px 6px 6px 12px;
    background: var(--ink);
    color: var(--paper);
    font-size: 17px;
    --fg: var(--paper);
    --bg: var(--ink);
  }

  .link {
    display: inline-flex;
    align-items: center;
    gap: 6px;
    justify-self: start;
    font-weight: 600;
    text-decoration: underline;
    text-decoration-thickness: 2px;
    text-underline-offset: 3px;
  }

  .link:hover {
    color: var(--accent);
  }

  .hint.ok {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    opacity: 1;
  }

  .toggle {
    position: relative;
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 16px;
    cursor: pointer;
  }

  .toggle span {
    display: grid;
  }

  .toggle strong {
    font-size: 14.5px;
    font-weight: 600;
  }

  .toggle small {
    font-size: 12.5px;
    opacity: 0.75;
  }

  .toggle input {
    position: absolute;
    opacity: 0;
    pointer-events: none;
  }

  .toggle i {
    position: relative;
    flex: none;
    width: 44px;
    height: 24px;
    border: 2px solid var(--ink);
    transition: background 140ms var(--ease);
  }

  .toggle i::after {
    content: "";
    position: absolute;
    top: 3px;
    left: 3px;
    width: 14px;
    height: 14px;
    background: var(--ink);
    transition: transform 160ms var(--ease);
  }

  .toggle input:checked + i {
    background: var(--accent);
  }

  .toggle input:checked + i::after {
    transform: translateX(20px);
  }

  .toggle input:focus-visible + i {
    outline: 2px solid var(--ink);
    outline-offset: 2px;
  }

  footer {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 12px 24px;
    border-top: 2px solid var(--ink);
    font-size: 13px;
  }
</style>

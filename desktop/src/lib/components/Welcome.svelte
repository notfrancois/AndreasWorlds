<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";

  const steps = $derived([
    {
      done: launcher.gameReady,
      title: "Find your game",
      text: "GTA San Andreas 1.0 US with CoopAndreas in its folder.",
      action: () => (launcher.settingsOpen = true),
      cta: "Game folder",
    },
    {
      done: launcher.keyReady,
      title: "Unlock the alpha",
      text: "A free beta key from the CoopAndreas Discord bot.",
      action: () => (launcher.settingsOpen = true),
      cta: "Beta key",
    },
    {
      done: launcher.servers.length > 0,
      title: "Join your crew",
      text: "Add the server that keeps your story.",
      action: () => (launcher.dialog = { mode: "add" }),
      cta: "Add server",
    },
  ]);
</script>

<section class="welcome panel mid">
  <span class="label">Story co-op that remembers</span>
  <h1 class="gothic">One world.<br />Your whole crew.</h1>
  <p class="lead">
    The server keeps the save. Everyone loads the same story, and every mission the host passes is still there next
    time.
  </p>
  <ol class="steps">
    {#each steps as step, index (step.title)}
      <li class:done={step.done}>
        <span class="num gothic">
          {#if step.done}<Icon name="check" size={18} />{:else}{index + 1}{/if}
        </span>
        <span class="copy">
          <strong>{step.title}</strong>
          <small>{step.text}</small>
        </span>
        {#if !step.done}
          <button class="btn" onclick={step.action}>{step.cta}</button>
        {/if}
      </li>
    {/each}
  </ol>
  <p class="note hint">The artwork appears here once the launcher finds your game.</p>
</section>

<style>
  .welcome {
    grid-area: art;
    display: flex;
    flex-direction: column;
    gap: 12px;
    padding: 24px 30px 20px;
  }

  h1 {
    font-size: 50px;
  }

  .lead {
    max-width: 440px;
    font-size: 15px;
    opacity: 0.85;
  }

  .steps {
    display: grid;
    gap: 8px;
    margin: 6px 0 0;
    padding: 0;
    list-style: none;
  }

  .steps li {
    display: grid;
    grid-template-columns: 38px 1fr auto;
    align-items: center;
    gap: 14px;
    padding: 9px 12px 9px 10px;
    background: color-mix(in srgb, var(--fg) 8%, transparent);
  }

  .steps li.done {
    opacity: 0.6;
  }

  .num {
    display: grid;
    place-items: center;
    width: 38px;
    height: 38px;
    background: var(--fg);
    color: var(--bg);
    font-size: 26px;
  }

  .copy {
    display: grid;
  }

  .copy strong {
    font-size: 15.5px;
    font-weight: 600;
  }

  .copy small {
    font-size: 13px;
    opacity: 0.75;
  }

  .note {
    margin-top: auto;
  }
</style>

<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";

  const steps = $derived([
    {
      done: launcher.gameReady,
      title: "Find your game",
      text: "GTA San Andreas 1.0 US with CoopAndreas installed.",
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
      text: "Add the server that keeps your story world.",
      action: () => (launcher.dialog = { mode: "add" }),
      cta: "Add server",
    },
  ]);
</script>

<div class="welcome">
  <span class="eyebrow">Persistent story co-op</span>
  <h1>One world.<br /><span>Your whole crew.</span></h1>
  <p class="lead">
    The server keeps your story. Everyone loads the same world, and every mission the host passes is saved for next
    time.
  </p>
  <ol class="steps">
    {#each steps as step, index (step.title)}
      <li class:done={step.done} style:animation-delay="{120 + index * 70}ms">
        <span class="badge mono">
          {#if step.done}<Icon name="check" size={14} />{:else}0{index + 1}{/if}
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
</div>

<style>
  .welcome {
    display: grid;
    gap: 14px;
    max-width: 560px;
    animation: rise 420ms var(--ease) both;
  }

  h1 {
    margin: 0;
    font-family: var(--font-display);
    font-weight: 400;
    font-size: 60px;
    line-height: 0.95;
    text-transform: uppercase;
    letter-spacing: 0.01em;
  }

  h1 span {
    background: var(--sunset);
    -webkit-background-clip: text;
    background-clip: text;
    color: transparent;
  }

  .lead {
    margin: 0;
    color: var(--muted);
    font-size: 14.5px;
    max-width: 520px;
  }

  .steps {
    list-style: none;
    margin: 4px 0 0;
    padding: 0;
    display: grid;
    gap: 8px;
  }

  .steps li {
    display: flex;
    align-items: center;
    gap: 14px;
    padding: 10px 10px 10px 14px;
    border-radius: var(--radius);
    background: rgba(17, 14, 24, 0.66);
    border: 1px solid var(--line);
    animation: rise 420ms var(--ease) both;
  }

  .badge {
    display: grid;
    place-items: center;
    width: 30px;
    height: 30px;
    border-radius: 9px;
    font-size: 12px;
    color: var(--orange);
    background: var(--sunset-soft);
    border: 1px solid rgba(255, 138, 61, 0.22);
    flex: none;
  }

  .done .badge {
    color: var(--good);
    background: rgba(95, 227, 161, 0.08);
    border-color: rgba(95, 227, 161, 0.22);
  }

  .copy {
    flex: 1;
    display: grid;
  }

  .copy small {
    color: var(--muted);
    font-size: 12.5px;
  }

  .done strong {
    color: var(--muted);
  }
</style>

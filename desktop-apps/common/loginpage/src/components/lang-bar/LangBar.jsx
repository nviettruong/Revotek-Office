// Added for Revotek Office on 2026-12-28: one-click interface language bar
import { For } from "solid-js";
import { settings } from "@/stores/settings";
import { MAIN_LANGS, changeLanguage } from "@/services/settings-sync";
import styles from "./LangBar.module.css";

export function LangBar() {
  const isActive = (code) => code.startsWith("zh") ? settings.lang === code : settings.lang?.slice(0, 2) === code.slice(0, 2);

  return (
    <div class={styles.bar} role="group" aria-label="Language">
      <For each={MAIN_LANGS}>
        {(l) => (
          <button
            type="button"
            lang={l.code}
            class={styles.lang}
            classList={{ [styles.active]: isActive(l.code) }}
            aria-pressed={isActive(l.code)}
            onClick={() => !isActive(l.code) && changeLanguage(l.code)}
          >
            {l.name}
          </button>
        )}
      </For>
    </div>
  );
}

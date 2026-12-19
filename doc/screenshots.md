# Screenshots

Signature Master 0.2.1 on Windows 11 at 125% scaling, with the self-signed test certificate and
requests made by a script against a desk listening on the loopback address. The repositories and
runs in them are examples.

## Requests

A pending request from a GitHub Actions run whose token verified, every check passed, waiting for
Sign or Reject. The list also holds another verified request, one refused by its checks and one
sent from outside Actions.

![Requests, light theme](screenshots/requests-light.png)

The same in the dark theme, which follows Windows (or `--color-scheme dark`).

![Requests, dark theme](screenshots/requests-dark.png)

Before any job has asked: the list says where jobs reach the desk.

![Requests, empty](screenshots/requests-empty.png)

A signed request: both files signed with `signtool`, by the person at the desk.

![A signed request](screenshots/request-signed.png)

A request sent without a token, from outside GitHub Actions, rejected with a reason the job sees.

![A rejected request](screenshots/request-rejected.png)

A request whose token names another ref than its manifest: refused by the checks before any file
was taken.

![A refused request](screenshots/request-refused.png)

## Signature log

Every signature, refusal and rejection, one line per file, appended and never edited, with a
search, filters and CSV export.

![The signature log](screenshots/log.png)

## Settings

Signing: automatic signing (off by default), the PIN setting that is not built yet, and starting
with Windows.

![Settings, Signing](screenshots/settings-signing.png)

Certificate: the certificate from the user store, the timestamp server and `signtool`.

![Settings, Certificate](screenshots/settings-certificate.png)

Listening: the address, the port and the work directory.

![Settings, Listening](screenshots/settings-listening.png)

Access: the GitHub owner, the repositories and the refs a request must come from. All three are
empty on a new installation except the ref pattern.

![Settings, Access](screenshots/settings-callers.png)

## Notices and the tray

A notice while the test certificate is in use. Notices sit at the bottom of the window until
dismissed.

![The test certificate notice](screenshots/toast.png)

The tray menu. Closing the window hides the desk here; only Quit stops it.

![The tray menu](screenshots/tray-menu.png)

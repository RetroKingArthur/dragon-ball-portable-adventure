#!/bin/sh
# Protects main with two rulesets, which GitHub offers for public repositories. Running it again replaces them.
#   "main: through pull requests"  no push, no force push, no deleting; a change needs a pull request that a code owner approves.
#   "main: build passes"           the check "build" (workflows/build.yml) has to be green.
# Who administers the repository may merge a pull request without them, because nobody can approve their own.
set -eu
repo=${1:-$(gh repo view --json nameWithOwner --jq .nameWithOwner)}

ruleset() {  # name, rules
    printf '{"name": "%s", "target": "branch", "enforcement": "active",
        "conditions": {"ref_name": {"include": ["~DEFAULT_BRANCH"], "exclude": []}},
        "bypass_actors": [{"actor_type": "RepositoryRole", "actor_id": 5, "bypass_mode": "pull_request"}],
        "rules": %s}' "$1" "$2" | gh api -X POST "repos/$repo/rulesets" --input - --jq .name
}

for id in $(gh api "repos/$repo/rulesets" --jq '.[] | select(.name | startswith("main: ")) | .id'); do
    gh api -X DELETE "repos/$repo/rulesets/$id"
done
ruleset "main: through pull requests" '[{"type": "deletion"}, {"type": "non_fast_forward"}, {"type": "update"},
    {"type": "pull_request", "parameters": {"required_approving_review_count": 1, "require_code_owner_review": true, "dismiss_stale_reviews_on_push": true,
        "require_last_push_approval": false, "required_review_thread_resolution": true}}]'
ruleset "main: build passes" '[{"type": "required_status_checks", "parameters": {"strict_required_status_checks_policy": false,
    "required_status_checks": [{"context": "build"}]}}]'

#!/usr/bin/env bash
# Decides which jobs of ci.yml must run. The first job of the workflow starts it in a full clone.
#   mode=full  All jobs. This is also the result after each error of this script.
#   mode=docs  Only documents are different from a tree that passed. The jobs that read documents run.
#   mode=none  The same tree passed in a different run, or a pull request run tests it now.
# A tree passed if a full run of ci.yml with this tree was successful. The job "shaders" of a full run makes an artifact with
# the name tree-<hash>. The tree has ci.yml, thus the run had the same jobs. A run from a fork does not count.
set -uo pipefail

repo=$GITHUB_REPOSITORY
workflow=.github/workflows/ci.yml

finish() {
  echo "mode=$1" >> "$GITHUB_OUTPUT"
  echo "$1: $2" | tee -a "$GITHUB_STEP_SUMMARY"
  exit 0
}

# Prints the address of a successful full run with this tree, or nothing. An error of the API is an error of the function.
passed_run() {
  local ids id url
  ids=$(gh api "repos/$repo/actions/artifacts?name=tree-$1&per_page=100" --jq '.artifacts[]
    | select(.name == "tree-'"$1"'" and (.expired | not))
    | .workflow_run | select(.repository_id == .head_repository_id) | .id') || return 1
  for id in $ids; do
    url=$(gh api "repos/$repo/actions/runs/$id" --jq 'select(.status == "completed" and .conclusion == "success"
      and .path == "'"$workflow"'" and .repository.id == .head_repository.id
      and (.event == "push" or .event == "pull_request")) | .html_url') || return 1
    if [ -n "$url" ]; then
      echo "$url"
      return 0
    fi
  done
}

if [ "${GITHUB_RUN_ATTEMPT:-1}" != 1 ]; then
  finish full "A person started this run again."
fi
tree=$(git rev-parse --verify 'HEAD^{tree}') || finish full "git cannot read the tree."

# A push to a branch with an open pull request starts two runs. If the branch has all commits of main, the merge commit of the
# pull request has the same tree as the branch. Without that run, for example before GitHub starts it, this run tests all.
if [ "$GITHUB_EVENT_NAME" = push ] && [ "$GITHUB_REF" != refs/heads/main ] &&
  git merge-base --is-ancestor origin/main HEAD; then
  url=$(gh api --method GET "repos/$repo/actions/runs" -f event=pull_request -f head_sha="$GITHUB_SHA" --jq '.workflow_runs[]
    | select(.path == "'"$workflow"'" and .repository.id == .head_repository.id and .head_branch == "'"$GITHUB_REF_NAME"'"
      and (.status != "completed" or .conclusion == "success")) | .html_url') || finish full "The GitHub API gave an error."
  if [ -n "$url" ]; then
    finish none "The run of the pull request tests the same tree: ${url%%$'\n'*}"
  fi
fi

# The newest commits come first. The first one is HEAD.
seen=" "
count=0
for old in $(git log -n 50 --format=%T HEAD); do
  case $seen in *" $old "*) continue ;; esac
  seen+="$old "
  files=$(git diff-tree -r --no-renames --name-only "$old" "$tree") || finish full "git cannot compare the trees."
  if grep -qvE '^(docs/.*|[^/]+)\.md$' <<< "$files" && [ -n "$files" ]; then
    continue
  fi
  count=$((count + 1))
  if [ $count -gt 10 ]; then
    break
  fi
  url=$(passed_run "$old") || finish full "The GitHub API gave an error."
  if [ -n "$url" ]; then
    if [ "$old" = "$tree" ]; then
      finish none "The same tree passed: $url"
    fi
    finish docs "Only documents are different from a tree that passed: $url"
  fi
done
finish full "No run tested this tree."

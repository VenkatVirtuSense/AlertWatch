# Blue-green deployments for the config server

[Blue-Green deployments](https://martinfowler.com/bliki/BlueGreenDeployment.html)
are a technique for updating web servers with minimal, possibly zero downtime.

I want to set this up on the config server, so that I can do updates and rollbacks
easily without messing up the server's state.

This technique is already used on the update server for VstBalance, though it's
overkill there since nothing automated contacts it.

## The technique

You run two instances of your app server behind a reverse proxy. Instead of shutting
down the app server, updating it, and rebooting it, you update the server that isn't
live, test it out, then point the reverse proxy at it. If something fails you can
roll back the reverse proxy easily.

## The catches

They say you should separate database schema changes from app code changes to make
this easy - One update changes the DB, which is risky, and another changes the app code.
No update changes both at once. That way the risk is spread thinner.

Also, you have to use a database. Right now the front page of the config server is
generated from RAM. The database is used as a write-only log. So if I implemented this
right now, it wouldn't be an improvement - We'd still lose a lot of state during
the cutover, until the sensors report in again.

I didn't want to store the heartbeats in the database because that means I'd have to
use a non-monotonic time that can survive the server process ending, such as the
Unix epoch. But if I want state to survive the server process ending, that has to
happen anyway.

Both the servers also have to share a database. That's a bit of a problem since it's 
a SQLite file. I don't know if it's safe for two Docker containers to share a file
like that.

I think I'd like to use Redis. I tried it once, years ago, and the idea is very simple.
It doesn't have as many features as a full SQL RDBMS, but the fact that it's easy
to understand is appealing.

Maybe I could keep the SQLite DB, but run Redis in front of it like shared memory?

Using either Redis or PostgreSQL would be more annoying to develop with. I don't
want to admin a SQL server on my Linux VM. Redis isn't quite as bad. I could use
a Docker image for either, I guess.

I don't think SQLite is gonna fly as a shared-anything. And for blue-green to work,
I have to share the data store one way or another.

The advantage to Redis is that it's really simple and this is what it's already meant
for, being shared memory between multiple applications.

The advantage to PostgreSQL is that I wouldn't need to eventually add anything 'behind'
it. It can already survive shutdowns.

#include "utilities.h"
#include "splashkit.h"

string read_string(string prompt)
{
  write(prompt);
  return read_line();
}

double read_double(string prompt)
{
  string line = read_string(prompt);
  while (!is_double(line))
  {
    write_line("Please enter a float value.");
    line = read_string(prompt);
  }

  return to_double(line);
}

int read_integer_range(string prompt, int min, int max)
{
  string line = read_string(prompt);
  if (line == "q")
  {
    return 0;
  }

  while (!is_integer(line) || to_integer(line) < min || to_integer(line) > max)
  {
    write_line("Please enter a valid number.");
    line = read_string(prompt);

    if (line == "q")
    {
      return 0;
    }
  }
  return to_integer(line);
}

int read_integer(string prompt)
{
  string line = read_string(prompt);
  while (!is_integer(line))
  {
    write_line("Please enter a whole number.");
    line = read_string(prompt);
  }
  return to_integer(line);
}

bool read_boolean(string prompt)
{
  string line = read_string(prompt);
  
  while (!(line == "y") && !(line == "n"))
  {
    write_line("Please enter either y or n");
    line = read_string(prompt);
  }

  if (line == "y")
  {
    return true;
  }

  else if (line == "n")
  {
    return false;
  }

  return false;
}
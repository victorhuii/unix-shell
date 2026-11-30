import os,subprocess,tempfile,unittest
from pathlib import Path
BIN=Path(__file__).resolve().parents[1]/'build/shell'
class Tests(unittest.TestCase):
 def run_shell(self,text,cwd=None):return subprocess.run([str(BIN)],input=text,text=True,capture_output=True,cwd=cwd,timeout=5)
 def test_quotes_escaping_empty_arguments_and_literal_operators(self):
  r=self.run_shell('printf "<%s>\\n" "two words" \'\' \'a|b\' a\\ b\n');self.assertEqual(r.returncode,0);self.assertEqual(r.stdout,'<two words>\n<>\n<a|b>\n<a b>\n')
 def test_pipeline_exceeds_pipe_capacity_without_deadlock(self):
  child=self.run_shell('cat\nchild input\n');self.assertEqual(child.stdout,'child input\n');self.assertEqual(child.returncode,0)
  r=self.run_shell('seq 1 30000 | wc -l\n');self.assertEqual(r.returncode,0);self.assertEqual(int(r.stdout),30000)
 def test_redirections_append_stderr_and_builtin_fd_restore(self):
  with tempfile.TemporaryDirectory() as d:
   r=self.run_shell('printf hello > out\nprintf world >> out\ncat < out | tr a-z A-Z > upper\npwd > location\nprintf visible\nls missing 2> errors\n',d)
   self.assertEqual(Path(d,'out').read_text(),'helloworld');self.assertEqual(Path(d,'upper').read_text(),'HELLOWORLD');self.assertEqual(Path(d,'location').read_text().strip(),os.path.realpath(d));self.assertEqual(r.stdout,'visible');self.assertTrue(Path(d,'errors').read_text())
 def test_cd_parent_and_pipeline_builtin_isolation(self):
  with tempfile.TemporaryDirectory() as d:
   Path(d,'sub').mkdir();r=self.run_shell('cd sub\npwd\ncd / | cat\npwd\n',d);self.assertEqual(r.returncode,0);self.assertEqual(r.stdout.splitlines(),[os.path.realpath(d)+'/sub']*2)
 def test_errors_exit_status_and_no_execution_of_bad_syntax(self):
  for line in ['echo "unterminated\n','echo hi |\n','echo hi >\n']:
   r=self.run_shell(line);self.assertEqual(r.returncode,2);self.assertEqual(r.stdout,'')
  self.assertEqual(self.run_shell('no_such_command_91234\n').returncode,127);self.assertEqual(self.run_shell('false | true\n').returncode,0);self.assertEqual(self.run_shell('true | false\n').returncode,1);self.assertEqual(self.run_shell('exit 17\nprintf bad\n').returncode,17)
 def test_redirection_order(self):
  with tempfile.TemporaryDirectory() as d:
   r=self.run_shell('printf x > first > second\n',d);self.assertEqual(r.returncode,0);self.assertEqual(Path(d,'first').read_text(),'');self.assertEqual(Path(d,'second').read_text(),'x')

 def test_unsupported_operators_fail_instead_of_becoming_redirection_paths(self):
  with tempfile.TemporaryDirectory() as d:
   for command in ['echo hi 2>&1\n','echo hi && echo bad\n','echo hi; echo bad\n']:
    r=self.run_shell(command,d);self.assertEqual(r.returncode,2);self.assertEqual(r.stdout,'')
   self.assertFalse(Path(d,'&1').exists())
  env={k:v for k,v in os.environ.items() if k!='HOME'}
  r=subprocess.run([str(BIN)],input='cd\n',text=True,capture_output=True,env=env)
  self.assertEqual(r.returncode,1);self.assertIn('HOME is not set',r.stderr)

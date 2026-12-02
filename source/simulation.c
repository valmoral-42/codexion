/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:01 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:27:15 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	do_compiling(t_coder *coder)
{
	print_status(coder, "is compiling");
	pthread_mutex_lock(&coder->coder_mutex);
	coder->last_compile_start = get_time();
	pthread_mutex_unlock(&coder->coder_mutex);
	ft_usleep(coder, coder->params->time_to_compile);
	if (check_stop(coder) == 0)
	{
		pthread_mutex_lock(&coder->coder_mutex);
		coder->compile_counter++;
		pthread_mutex_unlock(&coder->coder_mutex);
	}
}

static void	do_post_compile(t_coder *coder)
{
	print_status(coder, "is debugging");
	ft_usleep(coder, coder->params->time_to_debug);
	print_status(coder, "is refactoring");
	ft_usleep(coder, coder->params->time_to_refactor);
}

static int	should_continue_compiling(t_coder *coder)
{
	int	count;

	pthread_mutex_lock(&coder->coder_mutex);
	count = coder->compile_counter;
	pthread_mutex_unlock(&coder->coder_mutex);
	if (count >= coder->params->number_of_compiles_required)
		return (0);
	return (1);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (coder->params->number_of_coders == 1)
	{
		print_status(coder, "has taken a dongle");
		while (check_stop(coder) == 0)
			usleep(1000);
		return (NULL);
	}
	wait_first_request(coder);
	while (check_stop(coder) == 0 && should_continue_compiling(coder))
	{
		if (take_dongles(coder) == 1)
			break ;
		do_compiling(coder);
		return_dongles(coder);
		if (check_stop(coder) == 1)
			break ;
		do_post_compile(coder);
	}
	return (NULL);
}

int	run_simulation(t_data *data)
{
	pthread_t	monitor_thread;
	pthread_t	*coder_threads;
	int			i;
	int			failed;

	coder_threads = malloc(data->params.number_of_coders * sizeof(pthread_t));
	if (!coder_threads)
		return (1);
	data->params.start_time = get_time();
	i = -1;
	while (++i < data->params.number_of_coders)
		data->coders[i].last_compile_start = data->params.start_time;
	if (pthread_create(&monitor_thread, NULL, monitor_routine, data) != 0)
		return (free(coder_threads), 1);
	i = -1;
	while (++i < data->params.number_of_coders)
		if (pthread_create(&coder_threads[i], NULL, coder_routine,
				&data->coders[i]) != 0 && (trigger_completion(data), 1))
			break ;
	failed = (i != data->params.number_of_coders);
	pthread_join(monitor_thread, NULL);
	while (--i >= 0)
		pthread_join(coder_threads[i], NULL);
	free(coder_threads);
	return (failed);
}
